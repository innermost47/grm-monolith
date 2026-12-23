// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PhraseClip.hpp"
#include "models/StepClip.hpp"

namespace instrument
{
	// What was copied last in the sequencer, for every track and every pattern: steps on one side, a stretch of a phrase on the other.
	struct SequenceClipboard
	{
		StepClip steps;
		PhraseClip phrase;
	};
}
