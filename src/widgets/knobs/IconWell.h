// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "models/window/ChoiceButton.hpp"
#include "widgets/shell/IconButton.h"

// A few choices side by side, an icon for each, the chosen one lit. They stand in a column, and in several where it is not high
// enough for them.
class IconWell final : public juce::Component
{
public:
	explicit IconWell(juce::Colour accent) : lit(accent) {}

	void paint(juce::Graphics &g) override;
	void resized() override;

	// Each button is called by the name of the well and its value. Says whether it is another set of choices.
	bool offer(std::vector<ui::ChoiceButton> offered);
	void light(int value);
	std::function<void(int value)> onChoose;

	bool isOffered() const { return !choices.empty(); }
	int widthIn(int height) const; // px it takes there, 0 where not one of them fits
	int heightIn(int height) const;
	int getChoice() const { return shown; } // the value that is lit
	IconButton *button(int value) const;

private:
	int rowsIn(int height) const;

	const juce::Colour lit;
	std::vector<ui::ChoiceButton> choices;
	std::vector<std::unique_ptr<IconButton>> buttons;
	int shown = -1;
};
