// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/Quantize.hpp"

namespace instrument
{
	// Stored in the session. The original Rewrite waited for a note in each bar.
	enum class RewriteMode { Bar, Loop, FirstNote, Always, Count };

	// How a take writes what the keys play over what a track had.
	struct TakeRules
	{
		bool strokes = false;  // of a drum: they ring side by side, whatever the phrase says
		Quantize grid;		   // given to a phrase that has none; off, it stays as played
	};
}
