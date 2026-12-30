// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// One sound of a shelf, as a list shows it.
	struct SoundEntry
	{
		juce::String name;
		juce::String category; // empty: none
		bool mine = false;	   // the user's: it can be renamed, moved, deleted
		int index = 0;		   // where the shelf finds it
		bool together = false; // several modules, that one musician plays
	};
}
