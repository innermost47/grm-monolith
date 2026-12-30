// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// A take as the list shows it.
	struct TakeEntry
	{
		juce::File file;
		juce::Time written;
		double seconds = 0.0; // of what is heard of it
		bool edited = false;
		juce::Time noted{}; // when what is known of it was written
		bool operator==(const TakeEntry &other) const { return file == other.file && file.getFileName() == other.file.getFileName() && written == other.written && seconds == other.seconds && edited == other.edited; }
	};
}
