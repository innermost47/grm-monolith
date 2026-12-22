// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "ParamControl.h"

// A parameter as a knob: its name under it, its value under the name when there is room, and the light dot of the gesture
// that moves it.
class ParamKnob final : public ParamControl
{
public:
	ParamKnob(UiContext &context, const juce::String &parameterId, juce::Colour accent);

	juce::Slider &getSlider() { return *slider; }
	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int MIN_HEIGHT = 58;  // name included
	static constexpr int WITH_VALUE = 84;  // from here the value is written too

private:
	void frame(double elapsedSeconds) override;
	juce::Rectangle<int> captionBounds() const override;
	bool showsValue() const { return getHeight() >= WITH_VALUE; }

	std::unique_ptr<juce::Slider> slider;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
};
