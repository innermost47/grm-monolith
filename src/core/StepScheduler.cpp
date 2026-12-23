// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/StepScheduler.h"
#include <algorithm>
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void StepScheduler::reset()
	{
		running = false;
		expectedPpq = 0.0;
		nextBoundary = 0.0;
	}

	int StepScheduler::process(const TransportState &t, double sampleRate, int numSamples, StepEvent *events, int capacity,
							   bool allowLateKey)
	{
		if (!t.playing || t.bpm <= 0.0 || sampleRate <= 0.0 || numSamples <= 0)
		{
			running = false;
			return 0;
		}

		const double quartersPerSample = t.bpm / (SECONDS_PER_MINUTE * sampleRate);
		const double blockEnd = t.ppq + quartersPerSample * numSamples;
		const double jumpTolerance = quartersPerSample * SCHEDULER_JUMP_TOLERANCE_SAMPLES;

		// A fresh start or a jump (relocation, loop) restarts the search half a sample before the new position,
		// so a boundary the host places exactly on its start position is played on the block's first sample.
		const double length = t.grid.quarters();
		const int steps = t.grid.count();
		const double bar = t.grid.barQuarters();
		const bool restarted = !running || grid.meter != t.grid.meter || grid.triplets != t.grid.triplets || grid.bars != t.grid.bars ||
			std::abs(std::remainder(t.barOrigin - origin, bar)) > jumpTolerance || std::abs(t.ppq - expectedPpq) > jumpTolerance;
		if (restarted)
		{
			grid = t.grid;
			origin = t.barOrigin;
			firstStep = t.bar * t.grid.barSteps();
			nextBoundary = std::ceil((t.ppq - origin - 0.5 * quartersPerSample) / length);
		}

		// A boundary belongs to the block holding its nearest sample.
		int count = 0;
		while (count < capacity)
		{
			const double offset = std::floor((origin + nextBoundary * length - t.ppq) / quartersPerSample + 0.5);
			// A pattern key may be rounded to the next sample by the host. At the block edge
			// leave this boundary pending until the next block's MIDI is available.
			if (offset >= numSamples || (allowLateKey && offset == numSamples - 1))
				break;
			const long long index = firstStep + static_cast<long long>(nextBoundary);
			events[count].ppq = origin + nextBoundary * length;
			events[count].sampleOffset = std::max(0, static_cast<int>(offset));
			events[count].step = static_cast<int>(((index % steps) + steps) % steps);
			++count;
			nextBoundary += 1.0;
		}

		running = true;
		expectedPpq = blockEnd;
		return count;
	}
}
