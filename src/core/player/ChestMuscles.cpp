// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/ChestMuscles.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	void ChestMuscles::tune(const Physique &physique)
	{
		weak = physique.strength[0];
		strong = physique.strength[1];
		diaphragm = physique.diaphragm;
	}

	// In a straight line between the two volumes measured, and down to nothing with the last tenth: empty lungs are those
	// that no effort empties further.
	double ChestMuscles::outwards(double air) const
	{
		const double share = std::max(0.0, air);
		return share < 0.1 ? weak * share / 0.1 : weak + (strong - weak) * (share - 0.1) / 0.8;
	}

	double ChestMuscles::needed(double push) const
	{
		return push < weak ? 0.1 * push / weak : 0.1 + 0.8 * (push - weak) / (strong - weak);
	}

	// The curve fitted by Lausted et al. (see Physiques) to the breaths in of men and women alike.
	double ChestMuscles::inwards(double air) const
	{
		const double empty = 100.0 * (1.0 - std::clamp(air, 0.0, 0.98));
		return diaphragm * std::max(0.0, 0.234 * std::log(empty) - 0.0828);
	}
}
