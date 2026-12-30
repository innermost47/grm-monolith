// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <vector>
#include "models/modules/ModuleSound.hpp"

namespace instrument
{
	// The instruments that one musician plays together, from the first module to the last.
	struct PlayerSound
	{
		std::string name;
		std::vector<ModuleSound> modules;
	};
}
