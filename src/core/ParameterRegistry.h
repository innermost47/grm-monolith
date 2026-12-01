// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/ParameterSource.h"
#include "models/ParamDef.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// Single source of truth for every automatable parameter (ids, ranges, defaults).
	class ParameterRegistry
	{
	public:
		static const std::vector<ParamDef> &definitions();

		// Settings filled with every parameter's default value.
		static Settings defaults();

		// Settings filled with the current value of every parameter of `source`.
		static Settings snapshot(const ParameterSource &source);

		// Copies every declared parameter into `out`, clamped to its declared range (missing ones take
		// their default). Returns false if any value is NaN or infinite.
		static bool sanitize(const Settings &in, Settings &out);
	};
}
