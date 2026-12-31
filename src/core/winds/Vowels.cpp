// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/Vowels.h"
#include <algorithm>
#include <cmath>
#include "core/player/MouthAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SAME = 2e-3; // of an organ's travel
		constexpr const auto &MEASURED = anatomy::VOWEL_GESTURES;
	}

	// The tongue of see, of ete and of bet behind rounded lips, the larynx down: the front rounded vowels of French or German.
	// How far the lips close, and what lies between the five measured vowels, are estimates.
	const std::array<Vowels::Named, Vowels::COUNT> &Vowels::all()
	{
		static const std::array<Named, COUNT> vowels = {{
			{"Ah - father", MEASURED[anatomy::VowelA]},
			{"Eh - bet", MEASURED[anatomy::VowelE]},
			{"Ay - French ete", {0.158, 0.775, 0.768, 0.512, 0.592, 0.0}},
			{"Ee - see", MEASURED[anatomy::VowelI]},
			{"Aw - bought", MEASURED[anatomy::VowelO]},
			{"Oh - French eau", {0.216, 0.440, 0.731, 0.260, 0.174, 0.0}},
			{"Oo - boot", MEASURED[anatomy::VowelU]},
			{"U - French tu", {0.212, 0.812, 0.930, 0.200, 0.300, 0.0}},
			{"Eu - French peu", {0.135, 0.758, 0.699, 0.250, 0.350, 0.0}},
			{"Oe - French coeur", {0.200, 0.705, 0.467, 0.350, 0.400, 0.0}},
		}};
		return vowels;
	}

	int Vowels::of(const MouthGesture &g)
	{
		const auto near = [&g](const Named &v)
		{
			const auto &o = v.gesture;
			return std::max({std::abs(g.jaw - o.jaw), std::abs(g.tongue - o.tongue), std::abs(g.height - o.height), std::abs(g.lips - o.lips),
				std::abs(g.larynx - o.larynx), std::abs(g.velum - o.velum)}) < SAME;
		};
		const auto found = std::find_if(all().begin(), all().end(), near);
		return found == all().end() ? NONE : static_cast<int>(found - all().begin());
	}
}
