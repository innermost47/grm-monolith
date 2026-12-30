// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/absorption/AbsorbentDelays.h"

namespace instrument
{
	// Schroeder all-passes (z^-M - g) / (1 - g z^-M) whose inner delays are absorbent (Jot, 1992): inside a room
	// line's loop each adds M modes and dense echoes, and since that delay loses what its length takes, like every
	// other delay of the network, the room's decay stays the one it was designed for.
	template <int COUNT>
	class AbsorbentAllpasses
	{
	public:
		void prepare(int i, int capacity) { delays.prepare(i, capacity, ROOM_DECAY_DIFFUSER_MIN_LENGTH); }
		void configure(int i, double length, const LineLoss &loss) { delays.configure(i, length, loss); }
		void reset() { delays.reset(); }
		void settle() { delays.settle(); }
		// One sample of every all-pass, in place.
		void process(double (&x)[COUNT], double gain)
		{
			double delayed[COUNT];
			delays.read(delayed);
			for (int i = 0; i < COUNT; ++i)
			{
				const double fed = x[i] + gain * delayed[i];
				delays.write(i, fed);
				x[i] = delayed[i] - gain * fed;
			}
		}

	private:
		AbsorbentDelays<COUNT> delays;
	};
}
