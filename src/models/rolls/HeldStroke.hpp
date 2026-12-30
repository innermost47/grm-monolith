// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/PhraseNote.hpp"

namespace instrument
{
	// Audio-side identity only. Copying an entire note would allocate its contour.
	struct HeldStroke
	{
		double start = 0.0, length = 0.0;
		int note = 0;
		double end() const { return start + length; }
		void remember(const PhraseNote &n) { start = n.start; length = n.length; note = n.note; }
	};
}
