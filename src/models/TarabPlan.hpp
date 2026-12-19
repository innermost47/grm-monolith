// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/TarabConstants.hpp"
#include "models/TarabWire.hpp"

namespace instrument
{
	// Immutable per-note designs have static lifetime on the solver thread.
	struct TarabPlan
	{
		std::array<const TarabWire *, tarab::CAPACITY> wires{};
		double loss = 0.0, tilt = 0.0, pickup = 0.0, level = 0.0;
		bool solo = false;
		int count = 0;
	};
}
