// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// The standalone application's own transport: plays at its own tempo, and goes back to the
	// start when stopped. Inside a host, the host's transport is used instead. Audio thread only.
	class InternalClock
	{
	public:
		void setNextPosition(double position) { ppq = position; }
		TransportState advance(bool playing, double bpm, double sampleRate, int numSamples);

	private:
		double ppq = 0.0;
	};
}
