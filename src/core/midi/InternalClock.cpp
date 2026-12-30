// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/InternalClock.h"
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	TransportState InternalClock::advance(bool playing, double bpm, double sampleRate, int numSamples)
	{
		if (!playing)
			ppq = 0.0;

		TransportState state{playing, ppq, bpm};
		if (playing && sampleRate > 0.0)
			ppq += bpm / (SECONDS_PER_MINUTE * sampleRate) * numSamples;
		return state;
	}
}
