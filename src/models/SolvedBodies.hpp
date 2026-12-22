// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BodyModuleParams.hpp"

namespace instrument
{
	// The four bodies as the network last solved them, for the window that draws their modes.
	struct SolvedBodies
	{
		BodyModuleParams modules[NUM_MODULES];
	};
}
