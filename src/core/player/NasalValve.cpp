// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/NasalValve.h"
#include <algorithm>
#include <cmath>
#include "core/player/voice/SingerAirways.h"

namespace instrument
{
	namespace
	{
		// A man's nose lets some 600 cm^3/s through at 150 Pa, where rhinomanometry measures it (estimate).
		constexpr double GENTLE_PULL = 150.0, GENTLE_FLOW = 6e-4;
		// And 139 l/min on average in his hardest sniff ("Peak nasal inspiratory flow: reference values for Thais", Siriraj
		// Medical Journal, 2015), which leaves the softness of its walls as the only unknown.
		constexpr double HARD_PULL = 9500.0, HARD_FLOW = 0.139 / 60.0;
	}

	void NasalValve::tune(int person)
	{
		// flow = wide sqrt(pull) / (1 + pull / soft), through both points.
		const double gentle = GENTLE_FLOW / std::sqrt(GENTLE_PULL), hard = HARD_FLOW / std::sqrt(HARD_PULL);
		soft = (hard * HARD_PULL - gentle * GENTLE_PULL) / (gentle - hard);
		const auto &airways = SingerAirways::get();
		wide = gentle * (1.0 + GENTLE_PULL / soft) * airways.nostrils(person) / airways.nostrils(0);
	}

	double NasalValve::flow(double pull) const { return pull > 0.0 ? wide * std::sqrt(pull) / (1.0 + pull / soft) : 0.0; }

	// `flow`, the other way round, up to the pull that draws the most.
	double NasalValve::narrowed(double flow) const
	{
		if (flow <= 0.0)
			return 1.0;
		const double beyond = wide * wide - 4.0 * flow * flow / soft;
		const double root = 0.5 * soft / flow * (wide - std::sqrt(std::max(0.0, beyond)));
		return 1.0 / (1.0 + std::min(1.0, root * root / soft));
	}
}
