// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <string>

namespace ui
{
	// One cell of an icon selector: the choice's name (tooltip and caption), its icon file, and whether choosing
	// it is heard (a silent choice is drawn dimmed and cannot be clicked).
	struct IconChoice
	{
		juce::String name;
		std::string file;
		bool active = true;
		juce::String symbol;
	};
}
