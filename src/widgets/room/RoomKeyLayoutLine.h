// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/room/RoomKeyLayout.hpp"

// A line of a menu for a layout of the key distances: its name, then its four curves along the piano, the farther the higher.
class RoomKeyLayoutLine final : public juce::PopupMenu::CustomComponent
{
public:
	RoomKeyLayoutLine(const instrument::RoomKeyLayout &layout, bool ticked);

	void getIdealSize(int &width, int &height) override;
	void paint(juce::Graphics &g) override;

private:
	const instrument::RoomKeyLayout layout;
	const bool ticked;
};
