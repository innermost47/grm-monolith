// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What makes a drum itself: its load, its air and its real dimensions.
	struct DrumHead
	{
		const char *name = "";
		// Areal density 1 + (ratio^2 - 1) (1 - tanh((r - radius) / width)) / 2, r from 0 to 1 (no load: ratio 1).
		double loadRatio = 1.0, loadRadius = 0.0, loadWidth = 0.091;
		const double *measured = nullptr; // ratios of the lowest modes to the first one, when measured
		int measuredCount = 0;
		bool offCentre = false; // the load, which then splits the modes that have a diameter
		// The air of the shell, moved by the head as a piston.
		double cavityHz = 0.0, cavityDecay = 0.0, cavityGain = 0.0;
		// The drum as built.
		double diameter = 0.35, thickness = 0.0004, tension = 3000.0, loss = 0.01, tilt = 0.0;
		double force = 3.0; // its hands, on the Force knob
		int material = 0;
		double level = 1.0; // of its real forces, brought to the instrument's
	};
}
