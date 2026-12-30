// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/Flutist.h"
#include <cmath>
#include "core/tuning/Tuning.h"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"

namespace grmtest
{
	using namespace instrument;

	namespace
	{
		constexpr int HARMONICS = 4, ABOVE_LOWEST = 5;
	}

	Flutist::Flutist(int made, int called) : spec(flutes::SPECS[made])
	{
		set("geom", spec.geom);
		set("exciter", ExciterBlow);
		set(flutes::PARAMETER, called < 0 ? made : called);
		set("size", Flutes::length(spec));
		set("thickness", spec.bore);
		set("pos", PARAM_POSITION_MIN);
		set("pickup", spec.geom == GEOM_CLOSED_TUBE ? PARAM_POSITION_MAX : PARAM_POSITION_MIN);
		set("force", flutes::FORCE);
		set("breathing", EndlessBreath);
		for (const auto &knob : flutes::JET)
			set(knob.id, spec.jet.*knob.value * knob.shown);
		set(flutes::PIPES_ID, spec.jet.pipes);
	}

	int Flutist::note() const { return spec.lowest + ABOVE_LOWEST; }
	double Flutist::hz() const { return Tuning::noteFrequency(note()); }

	int Flutist::harmonic(const Sound &x) const
	{
		int best = 1;
		double most = 0.0;
		for (int n = 1; n <= HARMONICS; ++n)
			for (int cents = -60; cents <= 60; cents += 6)
				if (const double a = partial(x, n * hz() * std::pow(2.0, cents / 1200.0)); a > most)
				{
					most = a;
					best = n;
				}
		return best;
	}
}
