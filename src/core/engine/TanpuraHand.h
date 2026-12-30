// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "models/modules/Model.hpp"

namespace instrument
{
	// The hand of the tanpuras that play by themselves: which wire comes next, and when. Audio thread.
	class TanpuraHand
	{
	public:
		// Those that may play, one bit for each module: while the transport runs, and at rest.
		void allow(unsigned whileRolling, unsigned atRest) { rolling = whileRolling; resting = atRest; }
		void reset()
		{
			for (int m = 0; m < NUM_MODULES; ++m)
				forget(m);
		}
		void forget(int module) { nextStroke[module] = countdown[module] = 0; }
		unsigned playing() const { return now; }

		// At the start of a block. Those that stop there, one bit each.
		unsigned follow(bool transportRuns)
		{
			const unsigned wanted = transportRuns ? rolling : resting, stopped = now & ~wanted;
			for (int m = 0; m < NUM_MODULES; ++m)
				if ((stopped >> m & 1u) != 0)
					forget(m);
			now = wanted;
			return stopped;
		}

		// Once per sample. strike(module, wire, key, strength).
		template <class Strike>
		void tick(const Model &model, Strike &&strike)
		{
			for (int i = 0; i < NUM_MODULES; ++i)
			{
				if (!model.modules[i].autoTanpura || !(now >> i & 1u))
					continue;
				if (countdown[i] <= 0)
				{
					const int stroke = nextStroke[i];
					const int course = courses::TANPURA_ORDER[stroke];
					if (!model.modules[i].stringCourse || model.modules[i].stringCourse == course + 1)
						strike(i, stroke, courses::TANPURA_KEYS[course], model.tanpuraTouch[i][stroke]);
					countdown[i] = model.tanpuraSamples[i][stroke];
					nextStroke[i] = (stroke + 1) % AUTO_WIRES;
				}
				--countdown[i];
			}
		}

	private:
		int nextStroke[NUM_MODULES]{}, countdown[NUM_MODULES]{};
		unsigned rolling = ~0u, resting = 0, now = 0; // now: those of this block
	};
}
