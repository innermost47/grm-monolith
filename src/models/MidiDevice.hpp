// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// A controller, plugged in or not: what the system calls it, and the name it shows.
	struct MidiDevice
	{
		juce::String id, name;
		bool operator==(const MidiDevice &other) const { return id == other.id; }
	};
}
