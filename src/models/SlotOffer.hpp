// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// What the menu of a key offers (SlotMenu).
struct SlotOffer
{
	juce::String title;
	bool paste = false, clone = false, clear = false;
	juce::String spread; // one more thing, of a pattern: its instrument, for all of them
};
