// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include "models/recording/TakeNotes.hpp"

namespace instrument
{
	// What is known of a take stands beside it, in Edits/<its file>.json: the take itself is never written again. The two go together,
	// whether it is renamed or deleted.
	class TakeStore
	{
	public:
		static juce::File beside(const juce::File &take);
		static TakeNotes read(const juce::File &take, std::int64_t frames); // nothing when it is about another sound
		static bool write(const juce::File &take, std::int64_t frames, const TakeNotes &notes);
		static void level(const juce::File &take, const TakeShape &shape, const TakeLevels &levels); // when that is still its shape
		static juce::String rename(const juce::File &take, const juce::String &wanted, juce::File &renamed); // what to say, empty when it is done
		static juce::String remove(const juce::File &take);													 // to the trash
	};
}
