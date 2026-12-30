// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/strings/SweepRates.hpp"
#include <optional>
#include "core/strings/sympathetic/ChikariConstants.hpp"
#include "models/piano/SteelWire.hpp"
#include "models/strings/PluckPlan.hpp"

namespace instrument
{
	struct ChikariPlan
	{
		std::array<std::optional<SteelWire>, chikari::COUNT> wires{};
		PluckPlan mizrab;
		SweepRates rates;
		bool enabled = false;

		bool handles(int key) const
		{
			if (!enabled)
				return false;
			if (key == chikari::SWEEP || key == chikari::REVERSE)
				return true;
			for (int i = 0; i < chikari::COUNT; ++i)
				if (wires[i] && key == chikari::KEYS[i])
					return true;
			return false;
		}
	};
}
