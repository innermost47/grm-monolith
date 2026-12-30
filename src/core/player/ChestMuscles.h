// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/Physique.hpp"

namespace instrument
{
	// The muscles that breathe, at their hardest: the diaphragm draws the air in, the belly pushes it out. Both pull on one
	// chest, so the air it holds sets what each can do: full lungs blow hard and draw feebly, empty ones the opposite.
	class ChestMuscles
	{
	public:
		void tune(const Physique &physique);
		double outwards(double air) const; // Pa, with that share of the vital capacity left
		double inwards(double air) const;  // Pa
		double needed(double push) const;  // the share of air under which no effort blows at that pressure

	private:
		double weak = 0.0, strong = 1.0, diaphragm = 0.0; // Pa
	};
}
