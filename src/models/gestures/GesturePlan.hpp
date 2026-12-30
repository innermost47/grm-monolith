// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "models/gestures/LfoTarget.hpp"

namespace instrument
{
	// The gestures of all the modules, ready to be played: which ones run, and what each knob follows (GestureRouting).
	struct GesturePlan
	{
		static constexpr int GESTURES = NUM_MODULES * LFOS_PER_MODULE;
		static constexpr int indexOf(int module, int slot) { return module * LFOS_PER_MODULE + slot; }

		// What a knob, or another gesture, follows.
		struct Source
		{
			int gesture = -1;
			double amount = 0.0;
		};
		struct Move
		{
			int target = LfoNone;
			Source source;
		};

		std::array<int, GESTURES> order{}; // each after those that move it
		int count = 0;
		std::array<Source, GESTURES> pace{}, reach{};
		std::array<std::array<Move, LfoRateBase>, NUM_MODULES> knobs{};
		std::array<int, NUM_MODULES> moved{}; // how many knobs of each module
		std::array<Source, NUM_MODULES> distance{}, pan{};
		unsigned movingPlaces = 0;
	};
}
