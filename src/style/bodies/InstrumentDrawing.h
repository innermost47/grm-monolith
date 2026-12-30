// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "style/BodySketch.h"
#include "style/bodies/InstrumentPlan.h"
#include "style/bodies/Strand.h"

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
	void sympathetic();
	void bridge();
	void strings();
	void hands();
	void lines(); // the strings, for a hand that plays them here
	void through();

	// From the plan (px, the neck up, the middle of the table at the origin) to the sheet.
	sketch::Path put(sketch::Path path) const { path.applyTransform(turned); return path; }
	Spot put(Spot at) const { return at.transformedBy(turned); }
	juce::FillType shaded(juce::Colour light, Spot from, juce::Colour dark, Spot to, bool round) const;
	void pull(Spot at, Spot way, const char *knob);
	bool boxed() const { return plan.neck <= 0.0f; } // without a neck: every string has its own bridge
	float foot() const { return plan.shoulder.y * unit + 8.0f; } // of the neck
	float neckAt(float along) const; // px, half its width there
	Spot bridgeUnder(const ui::StringPose &string) const;
	// Whether that string is drawn: of those of a piano, too close to tell apart, one in a few, and whichever sounds.
	bool drawn(const std::vector<ui::StringPose> &strings, std::size_t index) const;
	float gapIn(const std::vector<ui::StringPose> &strings) const; // px between two of them on their bridge
	Strand strand(const ui::StringPose &string, float ahead = 0.0f) const; // `ahead`: of the main bridge, px
	void stand(Spot at, float reach, float depth); // a bridge seen from above
	void pin(Spot at, float radius);
	// The first string that a hand at `from` meets on its way, there along the strings.
	const ui::StringPose *nearest(float from, bool leftwards) const;
	const ui::StringPose *loudest() const; // the one the hand is on, in silence

	BodySketch &s;
	const ui::TablePose &t;
	const InstrumentPlan &plan;
	const juce::Colour wood, bowl;
	const bool skin;
	const float spread, bearing; // half widths of what carries the strings and of the whole bridge, for half a table of 1
	const juce::Colour carved;	 // the bridge
	float unit = 0.0f, stretch = 1.0f;	// px of half a table; how much longer a box grows with its strings
	float nut = 0.0f, seat = 0.0f;		// px along the strings from the middle of the table, towards the tail
	juce::AffineTransform turned;
	Spot rim;							// the middle of the section, where the table meets its bowl
	float deepest = 0.0f;				// px, of the section
	bool cut = false;
};
