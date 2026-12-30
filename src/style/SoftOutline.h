// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <JuceHeader.h>

// A closed form made of sides, each a curve of its own, with round corners between them.
class SoftOutline
{
public:
	using Side = std::vector<juce::Point<float>>;
	void add(Side side) { sides.push_back(std::move(side)); }
	void line(juce::Point<float> from, juce::Point<float> to) { add({from, to}); }
	juce::Path close(float corner) const; // corner: px it takes on each side

private:
	static Side cut(Side side, float length); // its start, shorter by that much
	std::vector<Side> sides;
};
