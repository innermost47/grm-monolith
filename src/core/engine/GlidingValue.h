// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A value the room changes while it sounds: it moves a share of the way to its target at every sample (a one-pole
	// glide), so a new configuration is heard as a movement, never as a click.
	class GlidingValue
	{
	public:
		void snap(double target) { value = target; }
		double toward(double target, double rate)
		{
			value += rate * (target - value);
			return value;
		}
		double current() const { return value; }

	private:
		double value = 0.0;
	};
}
