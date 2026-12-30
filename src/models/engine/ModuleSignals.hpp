// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// One sample of every module as it leaves its source: what the source radiates, and its panned output (the
	// direct sound, its pan modulation included).
	struct ModuleSignals
	{
		double source[NUM_MODULES] = {};
		double left[NUM_MODULES] = {};
		double right[NUM_MODULES] = {};
	};
}
