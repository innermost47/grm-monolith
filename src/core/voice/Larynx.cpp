// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/voice/Larynx.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"
#include "core/voice/FoldMuscles.h"
#include "core/voice/SingerAirways.h"
#include "core/voice/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		// Least lung pressure that makes the folds sound, against the pitch (Titze, "Phonation threshold pressure", JASA 91,
		// 1992): 0.14 + 0.06 (F0 / F0N)^2 kPa. Far above speech it stops rising: a light, thin register takes over.
		constexpr double THRESHOLD = 140.0, THRESHOLD_RISE = 60.0, THRESHOLD_LIMIT = 9.0;
		constexpr double JET_LOSS = 1.1; // of the dynamic pressure in the glottis
		constexpr double CRITICAL_REYNOLDS = 1200.0, TURBULENCE = 4e-7; // Pa per squared Reynolds number (Flanagan, Speech Analysis, 1972)
		constexpr double TURBULENCE_RATE = 20000.0; // Hz, at which those numbers follow one another
		constexpr double TURBULENCE_HZ = 2200.0; // most of the jet's noise lies under this
		constexpr double SMALLEST_OPENING = 1e-10, SMALLEST_LEAK = 1e-6; // m^2
		// The ear: how much of an error one period corrects, faster at the attack, and how far the tension may go.
		constexpr double EAR_ATTACK = 0.3, EAR = 0.03, TENSION_MIN = 0.55, TENSION_MAX = 1.6;
		constexpr int ATTACK_PERIODS = 10;
		constexpr double FIRST_TENSION = 0.76; // pressed by the breath, the folds sing sharper than they ring
		constexpr int FOLD_STEPS = 2; // per sample: the edges meet fast
		constexpr double BREATH_SECONDS = 0.02, MIDDLE_HZ = 1.3;
	}

	void Larynx::start(int singer, double sampleRate)
	{
		who = std::clamp(singer, 0, SINGER_COUNT - 1);
		dt = 1.0 / sampleRate;
		mouth.reset();
		lungs.reset();
		folds.reset();
		ventricular.reset();
		constricted = false;
		lungs.tune(SingerAirways::get().lungs(who), sampleRate);
		note = lungPressure = flow = turbulence = middle = last = clock = 0.0;
		tension = FIRST_TENSION;
		periods = 0;
	}

	void Larynx::shape(const AirwayModes &tract) { mouth.tune(tract, 1.0 / dt); }

	void Larynx::sing(double hz, double breath, double gap, double leak)
	{
		if (hz != note)
		{
			folds.hold(FoldMuscles::reach(anatomy::FOLDS[who], hz));
			note = hz;
		}
		const double height = hz / anatomy::SPEECH_HZ[who];
		targetPressure = breath * (THRESHOLD + THRESHOLD_RISE * std::min(height * height, THRESHOLD_LIMIT));
		if (lungPressure == 0.0)
			lungPressure = targetPressure;
		folds.adduct(0.0, gap);
		opening = leak;
	}

	void Larynx::constrict(double rate, double apart)
	{
		constricted = rate > 0.0;
		if (!constricted)
			return;
		ventricular.hold(FoldMuscles::ventricular(anatomy::VENTRICULAR[who], rate * note));
		ventricular.adduct(apart, 0.0);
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

	double Larynx::next(double bend, double support)
	{
		lungPressure += dt / BREATH_SECONDS * (targetPressure - lungPressure);
		const double area = std::max(folds.area() + opening, SMALLEST_OPENING);
		const double under = lungPressure * support - anatomy::LUNG_RESISTANCE * flow - lungs.pressure(), above = mouth.pressure();

		const double reynolds = 2.0 * std::abs(flow) * anatomy::AIR_DENSITY / (std::sqrt(area * PI) * anatomy::AIR_VISCOSITY);
		const double excess = reynolds * reynolds - CRITICAL_REYNOLDS * CRITICAL_REYNOLDS;
		const double hiss = excess > 0.0 ? TURBULENCE * excess * gauss(random) / std::sqrt(TURBULENCE_RATE * dt) : 0.0;
		turbulence += (1.0 - std::exp(-2.0 * PI * TURBULENCE_HZ * dt)) * (hiss - turbulence);

		// Both tubes answer this sample's flow at once: solve Bernoulli with their impedance.
		const double drop = under - above + turbulence, load = mouth.impedance() + lungs.impedance();
		const auto loss = [](double opening) { return JET_LOSS * anatomy::AIR_DENSITY / (2.0 * opening * opening); };
		const double upper = constricted ? loss(std::max(ventricular.area(), SMALLEST_LEAK)) : 0.0;
		const double jet = loss(area) + upper; // one jet after the other
		flow = std::copysign((std::sqrt(load * load + 4.0 * jet * std::abs(drop)) - load) / (2.0 * jet), drop);
		mouth.advance(flow);
		lungs.advance(flow);

		const double stretch = tension * bend;
		const double beforeFolds = under - lungs.impedance() * flow, beyond = above + mouth.impedance() * flow;
		const double between = beyond + upper * flow * std::abs(flow);
		for (int i = 0; i < FOLD_STEPS; ++i)
		{
			folds.move(beforeFolds, between, stretch * stretch, dt / FOLD_STEPS);
			if (constricted)
				ventricular.move(between, beyond, bend * bend, dt / FOLD_STEPS);
		}
		listen(note * bend);
		return flow;
	}
}
