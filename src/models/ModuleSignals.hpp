// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// One sample of every module's panned output, as it leaves its source.
	struct ModuleSignals
	{
		double left[NUM_MODULES] = {};
		double right[NUM_MODULES] = {};
	};
}
