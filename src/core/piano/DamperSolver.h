// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	using DamperWeights = std::array<double, BANK_MODE_CAPACITY>;

	class DamperSolver
	{
	public:
		static const DamperWeights &reference();
	};
}
