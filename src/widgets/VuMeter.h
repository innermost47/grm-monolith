// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"

class VuMeter : public juce::Component
{
public:
	VuMeter();

	void setPeaks(float left, float right);
	void paint(juce::Graphics&) override;

private:
	struct Side
	{
		float level = 0.0f, held = 0.0f;
		int hold = 0;
		void take(float peak);
	};
	Side left, right;
	void paintSide(juce::Graphics& g, juce::Rectangle<float> area, const Side& side) const;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VuMeter)
};
