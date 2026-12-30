// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>
#include "core/gestures/LfoGenerator.h"
#include "models/gestures/GesturePlan.hpp"

namespace instrument
{
	// The gestures of all the modules, moving. Each voice has its own, and so has the window: their phases differ.
	class GesturePlayer
	{
	public:
		GesturePlayer()
		{
			for (int g = 0; g < GesturePlan::GESTURES; ++g)
				oscillators[static_cast<std::size_t>(g)].seed(LFO_CHAOS_SEED + static_cast<unsigned>(g / LFOS_PER_MODULE + g % LFOS_PER_MODULE * NUM_MODULES));
		}

		void reset()
		{
			for (auto &oscillator : oscillators)
				oscillator.reset();
		}

		// `settings(gesture)` gives the LfoParams of a gesture.
		template <typename Settings>
		void advance(const GesturePlan &plan, const Settings &settings, double elapsed, double ppq, double bpm, double barQuarters)
		{
			moves.fill(false);
			for (int i = 0; i < plan.count; ++i)
			{
				const int gesture = plan.order[static_cast<std::size_t>(i)];
				const auto g = static_cast<std::size_t>(gesture);
				LfoParams p = settings(gesture);
				p.barQuarters = barQuarters;
				if (const auto pace = given(plan.pace[g]))
				{
					if (p.syncToBpm)
						p.syncDivision = std::clamp(p.syncDivision + static_cast<int>(std::round(*pace * LFO_DIVISION_SWING)), 0, LFO_SYNC_DIVISION_COUNT - 1);
					else
						p.rate = std::clamp(p.rate * std::exp2(*pace * LFO_RATE_OCTAVES), LFO_RATE_MIN, LFO_RATE_MAX);
				}
				p.depth = std::clamp(p.depth + given(plan.reach[g]).value_or(0.0) * LFO_UNIT_DEPTH, 0.0, 1.0);
				moves[g] = p.depth > LFO_MIN_DEPTH;
				if (moves[g])
					values[g] = oscillators[g].advance(p, elapsed, ppq, bpm);
			}
		}

		// What it gives now, -1 to 1; nothing while the gesture rests.
		std::optional<double> given(const GesturePlan::Source &source) const
		{
			if (source.gesture < 0 || !moves[static_cast<std::size_t>(source.gesture)])
				return std::nullopt;
			return values[static_cast<std::size_t>(source.gesture)] * source.amount;
		}

	private:
		std::array<LfoGenerator, GesturePlan::GESTURES> oscillators;
		std::array<double, GesturePlan::GESTURES> values{};
		std::array<bool, GesturePlan::GESTURES> moves{};
	};
}
