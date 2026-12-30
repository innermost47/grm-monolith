// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/AnalogSwitch.h"
#include "widgets/knobs/ParamControl.h"

// An on/off parameter: a switch with its name beside it.
class ParamSwitch final : public ParamControl
{
public:
	ParamSwitch(UiContext &context, const juce::String &parameterId, juce::Colour accent);
	void resized() override;
	AnalogSwitch &getButton() { return button; }
	bool isOn() const { return button.getToggleState(); }
	int preferredWidth() const; // px, its name in full

private:
	juce::Rectangle<int> captionBounds() const override { return getLocalBounds().withTrimmedLeft(LEVER_WIDTH + GAP); }
	juce::Justification captionSide() const override { return juce::Justification::centredLeft; }

	static constexpr int LEVER_WIDTH = 42, LEVER_HEIGHT = 22, GAP = 8;
	AnalogSwitch button;
	juce::AudioProcessorValueTreeState::ButtonAttachment link;
};
