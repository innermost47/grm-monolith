// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How fast the lowest mode of a key loses its amplitude, 1/s: `rate` as the body is, and what is added each time the Loss
	// knob goes up by its own value. Both 0 when the exciter holds the note.
	struct NoteFade
	{
		float rate = 0.0f, byLoss = 0.0f;
		int group = -1;
		bool operator==(const NoteFade &o) const { return rate == o.rate && byLoss == o.byLoss && group == o.group; }
	};
}
