// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>

namespace instrument
{
	// A song that comes with the application (tools/demos): what it is, what is worth opening in it, where it comes from.
	struct DemoSong
	{
		juce::String name, tells, look, source;
		double bpm = 0.0;
		int rank = 0;
		const char *data = nullptr;
		int bytes = 0;
	};
}
