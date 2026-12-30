// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "style/BodySketch.h"

// One string as it is drawn on an instrument: straight from its far end to the finger that stops it, and moving from there to
// its bridge.
class Strand
{
public:
	// `room`: px it swings by at most, when it sounds whole. `thickest`: px, of half of it, beside its neighbours.
	Strand(const BodySketch &sheet, const ui::StringPose &string, sketch::Spot bridge, sketch::Spot end, float room, float thickest);

	sketch::Spot still(float along) const { return bridge + (end - bridge) * along; } // 0 at its bridge, 1 at its far end
	sketch::Spot at(float along, float swing = 1.0f) const;
	float half() const; // px, of its thickness
	juce::Colour metal() const;
	sketch::Path shape() const; // of the whole of it now
	// `presence`: how much it stands out, 0 to 1. `echoes`: the places it has just left are seen too.
	void draw(BodySketch &onto, const juce::AffineTransform &turned, float presence, bool echoes) const;

private:
	const BodySketch &sheet;
	const ui::StringPose &string;
	const sketch::Spot bridge, end;
	const float thickest;
	sketch::Spot across; // the way it swings, `room` long
};
