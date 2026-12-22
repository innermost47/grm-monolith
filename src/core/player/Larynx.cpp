// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Larynx.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/player/FoldMuscles.h"
#include "core/player/Physiques.hpp"
#include "core/player/SingerAirways.h"
#include "core/player/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		// Least lung pressure that makes the folds sound, against the pitch (Titze, "Phonation threshold pressure", JASA 91,
		// 1992): 0.14 + 0.06 (F0 / F0N)^2 kPa. Far above speech it stops rising: a light, thin register takes over.
		constexpr double THRESHOLD = 140.0, THRESHOLD_RISE = 60.0, THRESHOLD_LIMIT = 9.0;
		constexpr double JET_LOSS = 1.1; // of the dynamic pressure in the glottis
		// The air's noise grows as the cube of its speed and the root of the opening (Stevens, "Airflow and turbulence noise
		// for fricative and stop consonants", JASA 50, 1971), past the Reynolds number where a jet breaks up. The level is
		// that of Flanagan (Speech Analysis, 1972) for 35 m/s through 0.05 cm^2, a whisper.
		constexpr double CRITICAL_REYNOLDS = 1200.0, TURBULENCE = 0.115; // Pa over (m/s)^3 m
		constexpr double TURBULENCE_RATE = 20000.0; // Hz, at which those numbers follow one another
		constexpr double STROUHAL = 0.14; // most of the noise lies under this many times speed over width: 2200 Hz for that whisper
		constexpr double SMALLEST_OPENING = 1e-10, SMALLEST_LEAK = 1e-6; // m^2
		// The ear: how much of an error one period corrects, faster at the attack, and how far the tension may go.
		constexpr double EAR_ATTACK = 0.3, EAR = 0.03, TENSION_MIN = 0.55, TENSION_MAX = 1.6;
		constexpr int ATTACK_PERIODS = 10;
		constexpr double FIRST_TENSION = 0.76; // pressed by the breath, the folds sing sharper than they ring
		constexpr int FOLD_STEPS = 2; // per sample: the edges meet fast
		constexpr double MIDDLE_HZ = 1.3;
		constexpr double ARYTENOID_SECONDS = 0.04; // to swing the folds aside (estimate)
		// Half the gap at the back of a deep breath, over the length of the folds: 1.5 cm^2 for a man (estimate).
		constexpr double WIDE_OPEN = 0.3;
		constexpr double CLOSED = 0.08, SINGING = 0.01; // the singer listens again once the folds have come back
	}

	void Larynx::start(int singer, double sampleRate)
	{
		who = std::clamp(singer, 0, SINGER_COUNT - 1);
		dt = 1.0 / sampleRate;
		head.reset();
		windpipe.reset();
		folds.reset();
		ventricular.reset();
		constricted = false;
		windpipe.tune(SingerAirways::get().lungs(who), sampleRate);
		note = aside = flow = turbulence = middle = last = clock = 0.0;
		tension = FIRST_TENSION;
		periods = 0;
	}

	void Larynx::shape(const AirwayModes &tract, double velum) { head.tune(tract, SingerAirways::get().nose(who), velum, 1.0 / dt); }

	void Larynx::sing(double hz, double gap, double leak)
	{
		if (hz != note)
		{
			folds.hold(FoldMuscles::reach(physique::PEOPLE[who].folds, hz));
			note = hz;
		}
		behind = gap;
		opening = leak;
	}

	bool Larynx::closed() const { return aside < CLOSED; }

	double Larynx::threshold() const
	{
		const double height = note / physique::PEOPLE[who].speechHz;
		return THRESHOLD + THRESHOLD_RISE * std::min(height * height, THRESHOLD_LIMIT);
	}

	void Larynx::constrict(double rate, double apart)
	{
		constricted = rate > 0.0;
		if (!constricted)
			return;
		ventricular.hold(FoldMuscles::ventricular(physique::PEOPLE[who].ventricular, rate * note));
		squeeze = apart;
	}

	// The singer hears the last two periods, so that a voice breaking into twos keeps its pitch.
	void Larynx::listen(double wanted)
	{
		const double x = folds.lowerPosition();
		middle += 2.0 * PI * MIDDLE_HZ * dt * (x - middle);
		const double now = x - middle;
		if (last < 0.0 && now >= 0.0)
		{
			crossed[0] = crossed[1];
			crossed[1] = crossed[2];
			crossed[2] = clock - dt * now / (now - last);
			++periods;
			if (periods > 2)
			{
				const double ratio = wanted * 0.5 * (crossed[2] - crossed[0]);
				if (ratio > 0.4 && ratio < 2.5)
					tension = std::clamp(tension * std::pow(ratio, periods < ATTACK_PERIODS ? EAR_ATTACK : EAR), TENSION_MIN, TENSION_MAX);
			}
		}
		last = now;
		clock += dt;
	}

	double Larynx::next(double bend, double push, bool inhaling)
	{
		aside += dt / ARYTENOID_SECONDS * ((inhaling ? 1.0 : 0.0) - aside);
		const double away = aside * WIDE_OPEN * physique::PEOPLE[who].folds.length;
		folds.adduct(0.0, behind + away);
		ventricular.adduct(squeeze, away);
		const double area = std::max(folds.area() + opening, SMALLEST_OPENING);
		const double under = push - anatomy::LUNG_RESISTANCE * flow - windpipe.pressure(), above = head.pressure();

		const double reynolds = 2.0 * std::abs(flow) * anatomy::AIR_DENSITY / (std::sqrt(area * PI) * anatomy::AIR_VISCOSITY);
		const double calm = CRITICAL_REYNOLDS / std::max(reynolds, CRITICAL_REYNOLDS), speed = std::abs(flow) / area, width = std::sqrt(area);
		const double hiss = calm < 1.0 ? (1.0 - calm * calm) * TURBULENCE * speed * speed * speed * width * gauss(random) / std::sqrt(TURBULENCE_RATE * dt) : 0.0;
		const double turn = 2.0 * PI * STROUHAL * speed / width * dt;
		turbulence += turn / (1.0 + turn) * (hiss - turbulence);

		// Both tubes answer this sample's flow at once: solve Bernoulli with their impedance.
		const double drop = under - above + turbulence, load = head.impedance() + windpipe.impedance();
		const auto loss = [](double opening) { return JET_LOSS * anatomy::AIR_DENSITY / (2.0 * opening * opening); };
		const double upper = constricted ? loss(std::max(ventricular.area(), SMALLEST_LEAK)) : 0.0;
		const double jet = loss(area) + upper; // one jet after the other
		flow = std::copysign((std::sqrt(load * load + 4.0 * jet * std::abs(drop)) - load) / (2.0 * jet), drop);
		head.advance(flow);
		windpipe.advance(flow);

		const double stretch = tension * bend;
		const double beforeFolds = under - windpipe.impedance() * flow, beyond = above + head.impedance() * flow;
		const double between = beyond + upper * flow * std::abs(flow);
		for (int i = 0; i < FOLD_STEPS; ++i)
		{
			folds.move(beforeFolds, between, stretch * stretch, dt / FOLD_STEPS);
			if (constricted)
				ventricular.move(between, beyond, bend * bend, dt / FOLD_STEPS);
		}
		if (aside < SINGING)
			listen(note * bend);
		return flow;
	}
}
