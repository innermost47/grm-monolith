// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// Two cloths before the window. They part as real ones do: the folds gather at the sides.
class Curtain final : public juce::Component
{
public:
	Curtain();

	void part() { parting = true; }
	void advance(double seconds);
	bool isClosed() const { return !parting; }

	void paint(juce::Graphics &g) override;

	void resized() override;

private:
	juce::Image left; // the right one is its mirror
	bool parting = false;
	float open = 0.0f; // 0 to 1
};
