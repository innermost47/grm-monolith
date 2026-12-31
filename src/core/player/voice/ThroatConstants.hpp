// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "core/player/Physiques.hpp"

// A throat, whoever it belongs to: that of a singer (Larynx) and that of someone who speaks (Throat).
namespace instrument::throat
{
	// Least lung pressure that makes the folds sound, against the pitch (Titze, "Phonation threshold pressure", JASA 91,
	// 1992): 0.14 + 0.06 (F0 / F0N)^2 kPa. Far above speech it stops rising: a light, thin register takes over.
	constexpr double THRESHOLD = 140.0, THRESHOLD_RISE = 60.0, THRESHOLD_LIMIT = 9.0;
	constexpr double JET_LOSS = 1.1; // of the dynamic pressure in the glottis
	constexpr double SMALLEST_OPENING = 1e-10, SMALLEST_LEAK = 1e-6; // m^2
	constexpr double TENSION_MIN = 0.55, TENSION_MAX = 1.6; // how far the ear may take the tension
	constexpr int ATTACK_PERIODS = 10;
	constexpr double FIRST_TENSION = 0.76; // pressed by the breath, the folds sing sharper than they ring
	constexpr int FOLD_STEPS = 2; // per sample: the edges meet fast
	constexpr double ARYTENOID_SECONDS = 0.04; // to swing the folds aside (estimate)
	// Half the gap at the back of a deep breath, over the length of the folds: 1.5 cm^2 for a man (estimate).
	constexpr double WIDE_OPEN = 0.3;
	constexpr double APART = 3e-3;	   // m, half of what lies between the ventricular folds of a plain voice (estimate)
	constexpr double LET_GO = 0.95; // of that: they hold nothing back any more
	constexpr double CLOSED = 0.08, SINGING = 0.01; // the singer listens again once the folds have come back

	// Larger folds speak lower, as a longer string: `hz` is the note times their size.
	inline double leastPressure(int who, double hz)
	{
		const double height = hz / physique::PEOPLE[who].speechHz;
		return THRESHOLD + THRESHOLD_RISE * std::min(height * height, THRESHOLD_LIMIT);
	}
}
