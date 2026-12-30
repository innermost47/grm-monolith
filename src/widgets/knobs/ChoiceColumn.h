// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "models/window/ChoiceButton.hpp"
#include "widgets/shell/IconButton.h"
#include "widgets/knobs/ParamControl.h"

// The few values of a parameter side by side, an icon for each, the chosen one lit. They stand in a column, and in several where
// it is not high enough for them.
class ChoiceColumn : public ParamControl
{
public:
	ChoiceColumn(UiContext &context, const juce::String &parameterId, juce::Colour accent);

	void paint(juce::Graphics &g) override;
	void resized() override;

	bool isOffered() const { return !choices.empty(); }
	int widthIn(int height) const; // px it takes there, 0 where not one of them fits
	int heightIn(int height) const;
	int getChoice() const { return shown; } // the value that is lit
	IconButton *button(int value) const;

protected:
	void offer(std::vector<ui::ChoiceButton> offered); // none: it has nothing to say here
	// The value that is heard, where the one that is kept means nothing.
	virtual int heard(int value) const { return value; }

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	void show();
	int rowsIn(int height) const;

	std::vector<ui::ChoiceButton> choices;
	std::vector<std::unique_ptr<IconButton>> buttons;
	juce::Component well; // that holds them
	juce::ParameterAttachment link;
	int kept = 0, shown = -1;
};
