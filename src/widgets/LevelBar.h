// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "ParamControl.h"

// A level lying down: what sounds on the left and on the right, and the fader's mark over them.
class LevelBar final : public ParamControl
{
public:
	using Peaks = std::function<std::array<float, 2>()>;
	LevelBar(UiContext &context, const juce::String &parameterId, juce::Colour accent, Peaks peaks);

	void paint(juce::Graphics &g) override;
	void resized() override { slider.setBounds(getLocalBounds()); }

private:
	void frame(double elapsedSeconds) override;
	juce::Rectangle<int> captionBounds() const override { return {}; }

	Peaks read;
	std::array<float, 2> levels{}; // shares of the bar
	bool clips = false;
	juce::Slider slider;
	juce::AudioProcessorValueTreeState::SliderAttachment link;
};
