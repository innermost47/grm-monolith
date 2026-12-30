// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <utility>
#include "models/sequencer/PatternInstrument.hpp"
#include "models/sequencer/PatternSnapshot.hpp"
#include "models/rolls/PhraseClip.hpp"
#include "models/sequencer/StepClip.hpp"

namespace instrument
{
	// What was copied last in the sequencer, for every track and every scene: steps or a stretch of a phrase, and a whole pattern.
	struct SequenceClipboard
	{
		void take(StepClip clip) { steps = std::move(clip), phrase = {}; }
		void take(PhraseClip clip) { phrase = std::move(clip), steps = {}; }
		bool holdsPhrase() const { return phrase.length > 0.0; }
		bool holds(bool aPhrase) const { return aPhrase ? holdsPhrase() : !steps.empty(); }

		StepClip steps;
		PhraseClip phrase;
		PatternSnapshot::Shared pattern; // nullptr: a blank one
		bool hasPattern = false;
		std::optional<PatternInstrument> instrument; // of that pattern
	};
}
