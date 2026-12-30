// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/sequencer/StepEvent.hpp"
#include "models/sequencer/TransportState.hpp"

namespace instrument
{
	// Finds the sample-accurate positions of the sequencer's step boundaries inside each audio block.
	// Follows the transport it is given: a restart, a relocation or a loop jump is detected and the step
	// lying exactly on the new position is played immediately, never early, never late. Audio thread only.
	class StepScheduler
	{
	public:
		void reset();

		// Writes at most `capacity` events, sorted by sample offset, and returns how many were written.
		int process(const TransportState &transport, double sampleRate, int numSamples, StepEvent *events, int capacity,
					bool allowLateKey = false);

	private:
		bool running = false;
		SequencerGrid grid{};
		double origin = 0.0;
		int firstStep = 0; // of the scene, at the origin
		double expectedPpq = 0.0;
		double nextBoundary = 0.0; // index of the next step boundary to play, in steps from ppq 0
	};
}
