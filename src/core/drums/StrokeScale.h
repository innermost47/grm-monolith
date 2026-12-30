// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// How loud what rings on a head is heard, against how it really moves: each stroke has a gain of its own in the mix, and they all
	// ring on the same head. What answers that head without being linear, the snares under it, must see it move as it really does:
	// the strokes count by the energy they brought, which dies away as the head does.
	class StrokeScale
	{
	public:
		void reset() { real = heard = STILL; }
		void setDecay(double perSecond, double dt); // of the amplitude of the head
		// One sample: the force that reaches the head, as it is heard, and the gain of its stroke. Returns the gain of all that rings.
		double follow(double force, double gain);

	private:
		static constexpr double STILL = 1e-6; // N^2: a head nobody struck is heard as it is
		double real = STILL, heard = STILL, keep = 1.0;
	};
}
