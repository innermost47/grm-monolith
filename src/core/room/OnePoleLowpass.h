// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// (1 - p) / (1 - p z^-1): unity at DC, the room's model of what a path's air or a line's absorption takes from the
	// high frequencies (Jot & Chaigne 1991). The pole is read at each call, so it may change while it runs.
	class OnePoleLowpass
	{
	public:
		void reset() { state = 0.0; }
		double process(double x, double pole)
		{
			state = (1.0 - pole) * x + pole * state;
			return state;
		}

	private:
		double state = 0.0;
	};
}
