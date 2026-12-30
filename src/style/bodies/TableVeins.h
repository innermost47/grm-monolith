// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/strings/TableRelief.hpp"
#include "style/bodies/InstrumentPlan.h"

// The lines that the matter of a table is made of: the veins of a wood along the strings, the rings of a skin around its
// middle. The table pushes them aside where it moves, as far as it stands high, like the strings above it.
class TableVeins
{
public:
	// `unit`: px of half the table. `stretch`: how much longer than its plan it is drawn.
	TableVeins(const InstrumentPlan &plan, float unit, float stretch, const instrument::TableRelief &relief);

	// `count`: across the table. `wander`: how far they stray from straight, as a share of `unit`. To be filled.
	sketch::Path wood(int count, float wander) const;
	sketch::Path skin() const; // to be filled too
	sketch::Path scales() const; // of a snake

private:
	struct Span
	{
		float from, to;
	};
	std::vector<Span> inside(float across) const; // where a line along the strings runs over the table
	float pushed(sketch::Spot at) const;		  // px, aside
	sketch::Path ribbon(const std::function<sketch::Spot(float)> &at, float from, float to) const; // a line of even breadth, carried by the table

	const instrument::TableRelief &relief;
	const float unit, free; // px; half the length of the part that moves
	std::vector<sketch::Spot> edge;
};
