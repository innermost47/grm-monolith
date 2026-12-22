// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/AbsorbentDelay.h"

namespace instrument
{
	// Schroeder all-pass (z^-M - g) / (1 - g z^-M) whose inner delay is absorbent (Jot, 1992): inside a room
	// line's loop it adds M modes and dense echoes, and since that delay loses what its length takes, like every
	// other delay of the network, the room's decay stays the one it was designed for.
	class AbsorbentAllpass
	{
	public:
		void prepare(int capacity) { delay.prepare(capacity, ROOM_DECAY_DIFFUSER_MIN_LENGTH); }
		void reset(double length, double lossGain) { delay.reset(length, lossGain); }
		void settle(double length, double lossGain) { delay.settle(length, lossGain); }
		double process(double x, double length, double gain, const LineLoss &loss);

	private:
		AbsorbentDelay delay;
	};
}
