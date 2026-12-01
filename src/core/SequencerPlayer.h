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
	// Turns the transport into sample-accurate sequencer steps and plays them on the engine.
	// Audio thread only, never allocates.
	class SequencerPlayer
	{
	public:
		void reset();

		// Finds this block's step boundaries; returns how many there are.
		int schedule(const TransportState &transport, double sampleRate, int numSamples);
		const StepEvent &event(int index) const { return events[index]; }

		// Triggers every unmuted, gated track of `step`.
		void playStep(SequencerData &data, Engine &engine, int step) const;

	private:
		StepScheduler scheduler;
		StepEvent events[MAX_STEP_EVENTS_PER_BLOCK];
	};
}
