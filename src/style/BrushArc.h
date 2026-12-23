// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// The value of a knob as one stroke of a brush around its dial: it lands, swells as it goes, and is lifted in a drop. The hand
// shows in little things that belong to the dial, not to the value: turning the knob never makes the ink move.
class BrushArc
{
public:
	juce::Point<float> centre;
	float radius = 0.0f;	// of the knob, that the widths are shares of
	float distance = 0.0f;	// of the stroke from the centre
	float start = 0.0f, end = 0.0f; // rad, clockwise from the top

	juce::Point<float> at(float share, float away = 0.0f) const; // `away` from the middle of the stroke, outwards
	// To be filled: from where the knob rests, the start of the dial as a rule, up to this share of it.
	juce::Path stroke(float share, float rest = 0.0f) const;
};
