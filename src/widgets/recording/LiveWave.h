// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

namespace instrument
{
	class LivePeaks;
}

// The last seconds of the take that is being recorded, the present at the right.
class LiveWave final : public juce::Component
{
public:
	LiveWave();
	void show(const instrument::LivePeaks *peaks); // each frame; null when nothing is recorded
	void paint(juce::Graphics &g) override;

private:
	const instrument::LivePeaks *source = nullptr; // only read within the frame that gives it
	std::vector<float> heights[2];
	int drawn = -1;
};
