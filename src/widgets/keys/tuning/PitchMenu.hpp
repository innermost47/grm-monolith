// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/tuning/Tuning.h"
#include "core/engine/CoreConstants.hpp"
#include <algorithm>

namespace pitchMenu
{
	using namespace instrument;

	// The notes of a list, one line an octave. Their ids are those of the flat parameter: `first` is the one of MIDI note 0.
	inline void addPitches(juce::PopupMenu &menu, int first, int chosen, const juce::StringArray &items)
	{
		if (first > 0)
			menu.addSeparator();
		for (int start = 0; start < MIDI_KEY_COUNT; start += OCTAVE_SEMITONES)
		{
			juce::PopupMenu octave;
			const int end = std::min(start + OCTAVE_SEMITONES, MIDI_KEY_COUNT);
			for (int n = start; n < end; ++n)
				octave.addItem(first + n + 1, items[first + n], true, first + n == chosen);
			const auto range = Tuning::noteName(start) + " - " + Tuning::noteName(end - 1);
			menu.addSubMenu(juce::String(range), octave, true, nullptr, chosen >= first + start && chosen < first + end);
		}
	}
}
