// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Larynx.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/voice/FoldMuscles.h"
#include "core/player/voice/ThroatConstants.hpp"
#include "core/player/Physiques.hpp"
#include "core/player/voice/SingerAirways.h"
#include "core/player/voice/VocalAnatomy.hpp"

namespace instrument
{
	namespace
	{
		using namespace throat;
		// The ear: how much of an error one period corrects, faster at the attack.
		constexpr double EAR_ATTACK = 0.3, EAR = 0.03;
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
		fresh = true;
		squeeze = squeezing = APART;
		windpipe.tune(SingerAirways::get().lungs(who), sampleRate);
		hiss.reset();
		note = aside = flow = 0.0;
		ready();
	}

	void Larynx::ready()
	{
		tension = FIRST_TENSION;
		ear.reset();
	}

	void Larynx::shape(const AirwayModes &tract, double velum) { head.tune(tract, who, velum, 1.0 / dt); }

	void Larynx::sing(double hz, double gap, double leak, double size)
	{
		if (hz != note || size != large)
		{
			folds.hold(FoldMuscles::reach(physique::PEOPLE[who].folds.times(size), hz));
			note = hz;
			large = size;
		}
		parting = gap;
		leaking = leak;
		if (fresh)
		{
			behind = gap;
			opening = leak;
		}
	}

	bool Larynx::closed() const { return aside < CLOSED; }

	double Larynx::threshold() const { return leastPressure(who, note * large); }

	void Larynx::constrict(double rate, double apart)
	{
		const bool wanted = rate > 0.0;
		squeezing = wanted ? apart : APART;
		if (fresh)
			squeeze = squeezing;
		if (!wanted)
			return;
		if (!constricted)
			ventricular.reset();
		constricted = true;
		ventricular.hold(FoldMuscles::ventricular(physique::PEOPLE[who].ventricular, rate * note));
	}

	void Larynx::listen(double wanted)
	{
		const double ratio = ear.hear(folds.lowerPosition(), wanted, dt);
		if (ratio > 0.4 && ratio < 2.5)
			tension = std::clamp(tension * std::pow(ratio, ear.periods() < ATTACK_PERIODS ? EAR_ATTACK : EAR), TENSION_MIN, TENSION_MAX);
	}

	double Larynx::next(double bend, double push, bool inhaling)
	{
		const double above = head.pressure();
		const double passed = pass(above, head.impedance(), bend, push, inhaling);
		head.advance(passed);
		return passed;
	}

	double Larynx::pass(double above, double impedance, double bend, double push, bool inhaling)
	{
		const double moved = dt / ARYTENOID_SECONDS;
		aside += moved * ((inhaling ? 1.0 : 0.0) - aside);
		behind += moved * (parting - behind); // struck harder or softer in the middle of a note, the cartilages take their time
		opening += moved * (leaking - opening);
		squeeze += moved * (squeezing - squeeze);
		constricted = constricted && (squeezing < APART || squeeze < LET_GO * APART);
		fresh = false;
		const double away = aside * WIDE_OPEN * physique::PEOPLE[who].folds.length * large;
		folds.adduct(0.0, behind + away);
		ventricular.adduct(squeeze, away);
		const double area = std::max(folds.area() + opening, SMALLEST_OPENING);
		const double under = push - anatomy::LUNG_RESISTANCE * flow - windpipe.pressure();

		// Both tubes answer this sample's flow at once: solve Bernoulli with their impedance.
		const double drop = under - above + hiss.next(flow, area, dt), load = impedance + windpipe.impedance();
		const auto loss = [](double opening) { return JET_LOSS * anatomy::AIR_DENSITY / (2.0 * opening * opening); };
		const double upper = constricted ? loss(std::max(ventricular.area(), SMALLEST_LEAK)) : 0.0;
		const double jet = loss(area) + upper; // one jet after the other
		flow = std::copysign((std::sqrt(load * load + 4.0 * jet * std::abs(drop)) - load) / (2.0 * jet), drop);
		windpipe.advance(flow);

		const double stretch = tension * bend;
		const double beforeFolds = under - windpipe.impedance() * flow, beyond = above + impedance * flow;
		const double between = beyond + upper * flow * std::abs(flow);
		for (int i = 0; i < FOLD_STEPS; ++i)
		{
			folds.move(beforeFolds, between, stretch * stretch, dt / FOLD_STEPS);
			if (constricted)
				ventricular.move(between, beyond, bend * bend, dt / FOLD_STEPS);
		}
		if (aside < SINGING && push != 0.0)
			listen(note * bend);
		return flow;
	}
}
