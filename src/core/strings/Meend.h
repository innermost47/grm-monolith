// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/strings/MeendLaw.hpp"
#include "models/strings/MeendTiming.hpp"

namespace instrument
{
	// A stopped wire pulled sideways by `pull` metres at its parda. The wire slides over the parda and the nut,
	// so its tension stays uniform: both segments lengthen and the axial stiffness turns the elongation into
	// tension (Hooke). Cheap enough for the audio thread; MeendSolver solves the laws it reads.
	class Meend
	{
	public:
		static double duration(const MeendTiming &timing, double travel, double spacing);
		static double progress(const MeendTiming &timing, double phase);
		// Tension over the unpulled tension.
		static double tensionRatio(const MeendLaw &law, double pull);
		// Speaking length (parda to bridge, now slanted) over the unpulled one.
		static double lengthRatio(const MeendLaw &law, double pull);
		// Played frequency over the unpulled one.
		static double pitchRatio(const MeendLaw &law, double pull);
		// Inverse of the solved parda law. Negative means unreachable on this fret.
		static double fractionForRatio(const MeendLaw &law, double ratio);
		// Lateral force the finger holds, over the unpulled tension: the two slanted segments pull it back.
		static double fingerForce(const MeendLaw &law, double pull);
	};
}
