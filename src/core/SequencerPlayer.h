// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "core/Engine.h"
#include "core/StepScheduler.h"
#include "models/SequencerData.h"
#include "models/StepEvent.hpp"
#include "models/TransportState.hpp"

namespace instrument
{
	// Turns the transport into sample-accurate sequencer steps and plays them on the engine. A step's note
	// lasts until the next step boundary (bowed, blown and sung notes sustain for the whole step).
	// Audio thread only, never allocates.
	class SequencerPlayer
	{
	public:
		void reset();

		// Finds this block's step boundaries; returns how many there are.
		int schedule(const TransportState &transport, double sampleRate, int numSamples);
		const StepEvent &event(int index) const { return events[index]; }

		// Releases the previous step's notes, then triggers every audible (see SequencerData), gated track of `step`.
		void playStep(SequencerData &data, Engine &engine, int step);

		// Releases every sounding step note (transport stopped).
		void releaseAll(Engine &engine);

	private:
		StepScheduler scheduler;
		StepEvent events[MAX_STEP_EVENTS_PER_BLOCK];
		bool sounding[SEQ_TRACKS] = {false, false, false, false};
	};
}
