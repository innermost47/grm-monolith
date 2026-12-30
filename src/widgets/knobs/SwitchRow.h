// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "widgets/knobs/ParamSwitch.h"

// The switches of a subject, together under its knobs: a fine line, or a small grid when they are too many for one.
class SwitchRow
{
public:
	using Switches = std::vector<ParamSwitch *>;

	static int height(const Switches &switches, int width); // px they take, 0 for none
	static void lay(const Switches &switches, juce::Rectangle<int> area);

private:
	static constexpr int LINE = 32, BETWEEN = 18; // px
	static int widest(const Switches &switches);
	static bool onOneLine(const Switches &switches, int width);
	static int columns(const Switches &switches, int width);
};
