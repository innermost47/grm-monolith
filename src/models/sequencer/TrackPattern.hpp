// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/dice/DrawnStep.hpp"
#include "models/dice/DrawRules.hpp"
#include "models/sequencer/StepState.hpp"

namespace instrument
{
	// One of the patterns of a track: its steps, bar after bar, over as many bars as it has. Every value is atomic: the audio
	// thread may play it while it changes.
	struct TrackPattern
	{
		using Steps = std::array<StepState, SEQ_CAPACITY>;
		Steps steps;
		std::atomic<int> bars{1};
		std::array<std::atomic<int>, SEQ_CURVES> curveTargets{}; // see StepCurves

		// A borrowed grid stays blank until a gesture changes it.
		std::atomic<int> lentBars{0};
		std::array<std::atomic<int>, SEQ_CURVES> lentTargets{};
		DrawRules lentDraw;
		std::atomic<bool> configured{false}; // explicit settings, including a return to the default values
		void borrow(const DrawRules &rules);
		// Back to its untouched state: no step on, every note at the default of its track.
		void reset(int track);
		bool isUntouched(int track) const;
		static void resetStep(StepState &step, int track);
		static bool isUntouched(const StepState &step, int track);
		static void straightenCurves(StepState &step);
		static void write(Steps &steps, const std::vector<DrawnStep> &drawn);
		// The first `count` steps. A silent one whose note was never chosen has the one before it.
		static std::vector<DrawnStep> read(const Steps &steps, int count, int track);
	};
}
