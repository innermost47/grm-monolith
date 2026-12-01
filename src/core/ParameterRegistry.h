// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/ParamDef.hpp"

namespace instrument
{
	// Single source of truth for every automatable parameter (ids, ranges, defaults).
	class ParameterRegistry
	{
	public:
		static const std::vector<ParamDef> &definitions();
	};
}
