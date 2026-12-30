// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/strings/SweepRates.hpp"
#include "models/strings/PluckPlan.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"
#include "models/piano/SteelWire.hpp"

namespace instrument
{
	// Immutable per-note designs have static lifetime on the solver thread.
	struct TarabPlan
	{
		std::array<const SteelWire *, tarab::CAPACITY> wires{};
		std::array<double, tarab::CAPACITY> tune{}; // what the peg adds to the pitch of the wire, as a ratio
		double loss = 0.0, tilt = 0.0, pickup = 0.0, level = 0.0;
		PluckPlan nail;
		double position = 0.0, sweepShare = 1.0;
		bool solo = false, play = false;
		SweepRates rates;
		bool sweepKey(int key) const
		{
			return rates.slow > 0.0 && (key == tarab::FORWARD_KEY || key == tarab::BACKWARD_KEY);
		}
		bool handles(int key) const
		{
			return sweepKey(key) || (play && key >= tarab::FIRST_KEY && key < tarab::FIRST_KEY + tarab::CAPACITY);
		}
		int count = 0;
		bool ownLoss = false; // its wires lose what their metal and the air take, `loss` and `tilt` around it
	};
}
