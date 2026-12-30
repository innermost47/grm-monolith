// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>

// What someone else adds under a menu, and does when it is chosen.
struct MenuExtra
{
	std::function<void(juce::PopupMenu &menu)> add;
	std::function<void(int chosen)> act; // it knows its own
};
