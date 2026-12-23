// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include "../models/ControlView.hpp"
#include "IconButton.h"

// The name of a curve at its left: the knob it moves, its shapes, and what clears it.
class PhraseCurveHead final : public juce::Component
{
public:
	PhraseCurveHead();

	void show(const instrument::ControlView &view, juce::Colour ink, bool written, bool front);
	std::function<void()> onShapes, onReset;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	instrument::ControlView control;
	juce::Colour colour;
	bool front = false;
	juce::TextButton shapes{"Shapes"};
	IconButton reset;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseCurveHead)
};
