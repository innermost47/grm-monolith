// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Half-sine contact force of a striker: total impulse (N.s) delivered over the contact time.
	// The impulse does not depend on the sample rate.
	class StrikePulse
	{
	public:
		void trigger(double impulse, double contactSeconds, double dt);
		void stop();
		double next();
		bool isActive() const { return index < length; }

	private:
		int length = 0;
		int index = 0;
		double peak = 0.0;
	};
}
