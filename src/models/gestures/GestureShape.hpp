// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Where a shape is evaluated: its share of the stretch it fills, and its place in the bar (quarter notes).
	struct ShapeContext
	{
		double x = 0.0;
		double beat = 0.0;	// from the phrase's start
		double inBar = 0.0;
		double barQuarters = 4.0;
		int bar = 0;
	};

	// A gesture ready to be written in a curve, 0 to 1. Always the same at the same place: nothing is drawn at random.
	struct GestureShape
	{
		const char *name;
		double (*value)(const ShapeContext &);
	};
}
