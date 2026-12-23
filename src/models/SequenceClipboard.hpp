// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PatternSnapshot.hpp"
#include "models/PhraseClip.hpp"
#include "models/StepClip.hpp"

namespace instrument
{
	// What was copied last in the sequencer, for every track and every scene: steps, a stretch of a phrase, a whole pattern.
	struct SequenceClipboard
	{
		StepClip steps;
		PhraseClip phrase;
		PatternSnapshot::Shared pattern; // nullptr: a blank one
		bool hasPattern = false;
	};
}
