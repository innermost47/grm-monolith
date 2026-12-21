// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/Tuning.h"
#include "core/CoreConstants.hpp"
#include <algorithm>

namespace pitchMenu
{
	using namespace instrument;

	// Pitch choices are grouped by octave but keep the same stable IDs as
	// the flat host parameter. A pinned pitch is absolute, even when Sa moves.
	inline void addPitches(juce::ComboBox &menu, int first, const juce::StringArray &items)
	{
		for (int i = 0; i < first; ++i)
			menu.addItem(items[i], i + 1);
		if (first)
			menu.addSeparator();
		for (int start = 0; start < MIDI_KEY_COUNT; start += OCTAVE_SEMITONES)
		{
			juce::PopupMenu octave;
			const int end = std::min(start + OCTAVE_SEMITONES, MIDI_KEY_COUNT);
			for (int n = start; n < end; ++n)
				octave.addItem(first + n + 1, items[first + n]);
			const auto range = Tuning::noteName(start) + " - " + Tuning::noteName(end - 1);
			menu.getRootMenu()->addSubMenu(juce::String(range), octave);
		}
	}
}
