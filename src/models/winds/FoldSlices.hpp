// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// One vocal fold in slices, from front to back: 1 to COUNT, held at both ends. What lies at 0 and COUNT + 1 is a mirror that makes them still.
	struct FoldSlices
	{
		static constexpr int COUNT = 7, LANES = 8, ROOM = 12;
		double lower[ROOM] = {}, upper[ROOM] = {}, body[ROOM] = {};				 // m, from their place at rest
		double lowerSpeed[ROOM] = {}, upperSpeed[ROOM] = {}, bodySpeed[ROOM] = {}; // m/s
		double own[ROOM] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};				 // of the springs of each slice
	};

	// Half of what lies between the two folds, at both levels: at 0 in front, at COUNT + 1 at the cartilages.
	struct GlottisSlices { double lower[FoldSlices::ROOM] = {}, upper[FoldSlices::ROOM] = {}; };

	// What one slice of one layer answers with; `yields` is one over its mass.
	struct FoldLayer { double yields, spring, contact, string, damping, touching, face; };
	struct FoldStep
	{
		FoldLayer lower, upper, body;
		double link, hardening, under, above, dt; // N/m, 1/m^2, Pa, Pa, s
	};
}
