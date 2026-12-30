// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "style/SketchShapes.h"

// What an instrument looks like from above, the neck up. The unit is half the width of its table, whose middle is the origin.
struct InstrumentPlan
{
	struct Bend
	{
		sketch::Spot from, to, end; // a curve of the left side of the body: its two handles, then where it leads
	};

	sketch::Spot shoulder;	  // where the body leaves the neck, on the left
	std::vector<Bend> bends;  // from there down to the tail
	float length;			  // of the free table, for a half width of 1
	float neck, nut;		  // half widths of the neck at the body, and at its end
	int frets;				  // on the neck
	bool arched;			  // frets that curve over the neck
	float spread;			  // half the width that carries the strings, where they cross their bridge
	float bridge;			  // half its length
	float opening;			  // where the sound hole is, towards the neck
	bool boxed;				  // straight walls and a flat back, seen cut through; a round bowl otherwise
	float small, large;		  // half widths drawn on a tall sheet, at both ends of the knob

	static constexpr float FREE = 0.92f; // of the table: the rest is glued on its rim

	static const InstrumentPlan &of(int kind);
	sketch::Path outline(float scale = 1.0f) const; // of the body
	float tail() const { return bends.back().end.y; }
};
