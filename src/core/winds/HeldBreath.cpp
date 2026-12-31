// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/winds/HeldBreath.h"
#include "core/engine/TrackParts.h"
#include "core/winds/BreathHand.h"

namespace instrument
{
	HeldBreath::HeldBreath()
	{
		for (auto &one : now)
			one.store(static_cast<float>(breathhand::ASKED));
	}

	void HeldBreath::blow(double blown, unsigned modules)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0)
				now[static_cast<std::size_t>(m)].store(static_cast<float>(blown), std::memory_order_relaxed);
	}

	// From the breath the note asks for, with the wheel at its bottom, to the hardest one.
	void HeldBreath::turn(double wheel, unsigned modules, const TrackParts &parts)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			if ((modules >> m & 1u) != 0 && BreathHand::byWheel(parts.body(m)))
				blow(breathhand::ASKED + (1.0 - breathhand::ASKED) * wheel, 1u << m);
	}
}
