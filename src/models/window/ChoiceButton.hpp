// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/window/ui.hpp"

namespace ui
{
	// One value of a parameter, chosen by its icon.
	struct ChoiceButton
	{
		int value;
		IconId icon;
		juce::String tip;
	};
}
