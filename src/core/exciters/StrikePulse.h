// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Contact force of a striker, F(t) = J t / tau^2 e^(-t / tau): total impulse J (N.s), rising fast and leaving slowly as
	// a lossy mallet does. A symmetric pulse, a half sine for one, cancels whole frequencies: a mode met one of them at
	// some strengths and not at others. With tau = Tc / 4 it is
	// within about 4 dB of the half sine that lasts Tc: a little softer in its body, a little brighter above.
	// The impulse does not depend on the sample rate.
	class StrikePulse
	{
	public:
		void trigger(double impulse, double contactSeconds, double dt);
		void stop();
		double next();
		bool isActive() const { return remaining > 0; }

	private:
		int remaining = 0;
		double decay = 0.0, rise = 0.0, force = 0.0;
	};
}
