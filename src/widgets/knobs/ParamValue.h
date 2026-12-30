// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamControl.h"

// A parameter as its value alone, dragged up and down or typed after a double-click.
class ParamValue final : public ParamControl
{
public:
	ParamValue(UiContext &context, const juce::String &parameterId, juce::Colour accent, juce::Justification side = juce::Justification::centredLeft);

	juce::Slider &getSlider() { return slider; }
	std::function<juce::String(double)> textOf; // in place of the parameter's own text
	void refresh() { repaint(); }

	void paint(juce::Graphics &g) override;
	void resized() override { slider.setBounds(getLocalBounds()); }

private:
	juce::Rectangle<int> captionBounds() const override { return {}; }
	void frame(double elapsedSeconds) override;
	const juce::Justification side;
	juce::Slider slider;
	juce::AudioProcessorValueTreeState::SliderAttachment link;
	float movedBy = 0.0f; // by a gesture
};
