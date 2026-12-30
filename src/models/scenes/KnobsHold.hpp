// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>
#include "models/scenes/Lineup.hpp"

namespace instrument
{
	// Whose sound the knobs hold: a scene, and one instrument of each module. A whole sound takes a while to be written into them:
	// `writes` is odd meanwhile, and grows, so that no other thread takes half of it for a sound, nor for a hand that turns a knob.
	struct KnobsHold
	{
		std::atomic<std::uint32_t> writes{0};
		std::atomic<int> scene{-1};
		std::atomic<std::uint32_t> lineup{0}; // Lineup

		void hold(int itsScene, const Lineup &itsLineup)
		{
			scene.store(itsScene);
			lineup.store(itsLineup.packed());
		}

		// Around the writing, however many times one stands inside another.
		class Writing
		{
		public:
			explicit Writing(KnobsHold &knobs) : held(knobs)
			{
				if (held.depth.fetch_add(1) == 0)
					held.writes.fetch_add(1);
			}
			~Writing()
			{
				if (held.depth.fetch_sub(1) == 1)
					held.writes.fetch_add(1);
			}
			Writing(const Writing &) = delete;
			Writing &operator=(const Writing &) = delete;

		private:
			KnobsHold &held;
		};

	private:
		std::atomic<int> depth{0};
	};
}
