// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/OpenMouth.h"
#include "core/player/AirwayAcoustics.h"
#include "core/player/Mouth.h"
#include "core/player/MouthAnatomy.hpp"

namespace instrument
{
	namespace
	{
		constexpr double TONGUE = 0.15, LIPS = 0.5; // how much of the way the tongue and the lips go too (estimates)
		constexpr double ABOVE = 1.1;				// of the note, where the first resonance is wanted
		constexpr double SPOKEN = 240.0;			// Hz: no vowel has its first resonance under that (Peterson & Barney 1952)
		constexpr double FOLLOWS = 0.1;				// of what is left, each millisecond
		constexpr int EVERY = 8, HALVINGS = 5;		// ms between two looks
	}

	MouthGesture OpenMouth::open(const MouthBuild &build, const MouthGesture &g, double hz)
	{
		auto wide = anatomy::WIDE_OPEN;
		wide.velum = g.velum;
		wide.ring = g.ring;
		wide.push = g.push;
		wide.tongue = g.tongue + TONGUE * (wide.tongue - g.tongue);
		wide.lips = g.lips + LIPS * (wide.lips - g.lips);
		if (count++ % EVERY == 0)
		{
			const double wanted = hz * ABOVE;
			const auto first = [&](double way, double guess)
			{
				auto shape = Mouth::airway(build, g.towards(wide, way));
				shape.pockets = beside;
				return AirwayAcoustics::resonance(shape, 0, guess);
			};
			goal = 0.0;
			if (double heard = wanted > SPOKEN ? first(0.0, 500.0) : wanted; heard < wanted)
			{
				double low = 0.0, high = 1.0;
				for (int i = 0; i < HALVINGS; ++i)
				{
					const double middle = 0.5 * (low + high);
					heard = first(middle, heard);
					(heard < wanted ? low : high) = middle;
				}
				goal = high;
			}
		}
		share += FOLLOWS * (goal - share);
		return share < 1e-3 ? g : g.towards(wide, share);
	}
}
