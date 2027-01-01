// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayPockets.hpp"
#include "models/winds/MouthBuild.hpp"
#include "models/winds/MouthGesture.hpp"

namespace instrument
{
	// Above the first resonance of a mouth the folds no longer start: singers open until it follows the note (Joliveau, Smith & Wolfe 2004). The
	// jaw does it; the tongue stays on its vowel and the lips stay round, or no word would be left.
	class OpenMouth
	{
	public:
		void start(const AirwayPockets &theirs) { *this = {}; beside = theirs; }
		// Once a millisecond: that mouth, opened for a note (Hz).
		MouthGesture open(const MouthBuild &build, const MouthGesture &gesture, double hz);

	private:
		double share = 0.0, goal = 0.0;
		int count = 0;
		AirwayPockets beside;
	};
}
