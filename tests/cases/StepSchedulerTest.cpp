// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/StepSchedulerTest.h"
#include <cmath>
#include <cstdio>
#include <vector>
#include "core/CoreConstants.hpp"
#include "core/StepScheduler.h"

namespace grmtest
{
	namespace
	{
		constexpr int BLOCK = 512;

		struct PlacedStep
		{
			double sample; // absolute sample index from the start of the run
			int step;
		};

		// Plays `blocks` blocks from `startPpq` and returns every step with its absolute sample position.
		std::vector<PlacedStep> play(instrument::StepScheduler &scheduler, double startPpq, double bpm, double sampleRate, int blocks, double firstSample = 0.0)
		{
			std::vector<PlacedStep> placed;
			instrument::StepEvent events[instrument::MAX_STEP_EVENTS_PER_BLOCK];
			const double qps = bpm / (instrument::SECONDS_PER_MINUTE * sampleRate);
			for (int b = 0; b < blocks; ++b)
			{
				const instrument::TransportState t{true, startPpq + qps * BLOCK * b, bpm};
				const int n = scheduler.process(t, sampleRate, BLOCK, events, instrument::MAX_STEP_EVENTS_PER_BLOCK);
				for (int i = 0; i < n; ++i)
					placed.push_back({firstSample + b * BLOCK + events[i].sampleOffset, events[i].step});
			}
			return placed;
		}

		void stop(instrument::StepScheduler &scheduler, double sampleRate)
		{
			instrument::StepEvent events[instrument::MAX_STEP_EVENTS_PER_BLOCK];
			scheduler.process({false, 0.0, 120.0}, sampleRate, BLOCK, events, instrument::MAX_STEP_EVENTS_PER_BLOCK);
		}

		bool expect(bool condition, const char *message)
		{
			std::printf("[%s] %s\n", condition ? "PASS" : "FAIL", message);
			return condition;
		}

		// Every step k must be at k * samplesPerStep (+ offset), within half a sample, with index k mod 16.
		bool onGrid(const std::vector<PlacedStep> &placed, double samplesPerStep, int firstIndex, double firstSample)
		{
			for (size_t i = 0; i < placed.size(); ++i)
			{
				const double expected = firstSample + static_cast<double>(i) * samplesPerStep;
				const int expectedStep = static_cast<int>((firstIndex + static_cast<int>(i)) % instrument::SEQ_STEPS);
				if (std::abs(placed[i].sample - expected) > 0.5 || placed[i].step != expectedStep)
				{
					std::printf("      step #%zu at %.1f (expected %.1f), index %d (expected %d)\n", i, placed[i].sample, expected, placed[i].step, expectedStep);
					return false;
				}
			}
			return !placed.empty();
		}
	}

	bool StepSchedulerTest::run()
	{
		bool ok = true;
		instrument::StepScheduler scheduler;

		// 120 BPM at 48 kHz: a sixteenth lasts exactly 6000 samples.
		auto placed = play(scheduler, 0.0, 120.0, 48000.0, 200);
		ok &= expect(onGrid(placed, 6000.0, 0, 0.0), "start at bar 1: step 0 on the very first sample, then every 6000 samples");

		stop(scheduler, 48000.0);
		placed = play(scheduler, 0.0, 120.0, 48000.0, 50);
		ok &= expect(onGrid(placed, 6000.0, 0, 0.0), "restart after stop: step 0 again on the first sample, no offset");

		stop(scheduler, 48000.0);
		placed = play(scheduler, 1.1, 120.0, 48000.0, 50);
		ok &= expect(onGrid(placed, 6000.0, 5, 0.15 * 24000.0), "restart mid-bar at 1.1 quarters: next step (5) exactly 0.15 quarter later");

		stop(scheduler, 48000.0);
		placed = play(scheduler, 1.0e-9, 120.0, 48000.0, 10);
		ok &= expect(!placed.empty() && placed[0].sample == 0.0 && placed[0].step == 0,
					 "host reporting a position a hair after the boundary still plays step 0 at once");

		stop(scheduler, 48000.0);
		play(scheduler, 0.0, 120.0, 48000.0, 30);
		placed = play(scheduler, 0.0, 120.0, 48000.0, 20);
		ok &= expect(onGrid(placed, 6000.0, 0, 0.0), "loop jump back to bar 1 without stop: step 0 replayed on time");

		// 133 BPM at 44.1 kHz: a non-integer step length (4973.68 samples).
		stop(scheduler, 44100.0);
		placed = play(scheduler, 0.0, 133.0, 44100.0, 400);
		ok &= expect(onGrid(placed, 44100.0 * 60.0 / 133.0 / 4.0, 0, 0.0), "non-integer step length stays within half a sample over 400 blocks");

		return ok;
	}
}
