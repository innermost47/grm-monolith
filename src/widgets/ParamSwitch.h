// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "AnalogSwitch.h"
#include "ParamControl.h"

// An on/off parameter: a switch with its name beside it, or under it in a cell as tall as a knob's.
class ParamSwitch final : public ParamControl
{
public:
	ParamSwitch(UiContext &context, const juce::String &parameterId, juce::Colour accent);
	void resized() override;
	AnalogSwitch &getButton() { return button; }

private:
	bool stacked() const { return getHeight() >= 50; }
	juce::Rectangle<int> captionBounds() const override;
	juce::Justification captionSide() const override { return stacked() ? juce::Justification::centred : juce::Justification::centredLeft; }

	static constexpr int LEVER_WIDTH = 42, LEVER_HEIGHT = 22, GAP = 8;
	AnalogSwitch button;
	juce::AudioProcessorValueTreeState::ButtonAttachment link;
};
