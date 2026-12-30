// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <JuceHeader.h>

// A knob that the hand cannot take past a limit that moves, such as another knob.
class BoundSlider final : public juce::Slider
{
public:
	BoundSlider() : juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox) {}
	std::function<double(double)> bound;
	double snapValue(double wanted, DragMode) override { return bound ? bound(wanted) : wanted; }
};
