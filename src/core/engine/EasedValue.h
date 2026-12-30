// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/GlidingValue.h"

namespace instrument
{
	// A value that a hand may throw from one end to the other while it is heard: it gathers speed before it glides. One that only
	// glides leaves at its full speed, which a loud sound turns into a click.
	class EasedValue
	{
	public:
		void snap(double target)
		{
			goal.snap(target);
			value.snap(target);
		}
		double toward(double target, double rate) { return value.toward(goal.toward(target, rate), rate); }
		double current() const { return value.current(); }

	private:
		GlidingValue goal, value;
	};
}
