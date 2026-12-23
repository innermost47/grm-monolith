// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../BodySketch.h"
#include "InstrumentPlan.h"

// A string on the body of an instrument: seen from above, then cut through under its bridge when there is room for it. Pulling
// its wood, its bone or its strings turns the knobs that size them.
class InstrumentDrawing
{
public:
	explicit InstrumentDrawing(BodySketch &sheet);

private:
	using Spot = sketch::Spot;

	void above();
	void neck();
	void table();
	void strings();
	void bridge();
	void hands();
	void through();

	// From the plan (px, the neck up, the middle of the table at the origin) to the sheet.
	sketch::Path put(sketch::Path path) const { path.applyTransform(turned); return path; }
	Spot put(Spot at) const { return at.transformedBy(turned); }
	juce::FillType shaded(juce::Colour light, Spot from, juce::Colour dark, Spot to, bool round) const;
	void pull(Spot at, Spot way, const char *knob);
	float swayAt(float along, float reachUp) const; // of the played string, px, for 0 at the bridge and 1 at the nut

	BodySketch &s;
	const ui::TablePose &t;
	const InstrumentPlan &plan;
	const juce::Colour wood, bowl;
	const bool skin;
	float unit = 0.0f, stretch = 1.0f;	// px of half a table; how much longer a box grows with its strings
	float nut = 0.0f, seat = 0.0f;		// px along the strings from the middle of the table, towards the tail
	juce::AffineTransform turned;
	Spot rim;							// the middle of the section, where the table meets its bowl
	float deepest = 0.0f;				// px, of the section
	bool cut = false;
};
