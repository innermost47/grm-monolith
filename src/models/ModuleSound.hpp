// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>
#include <string>

namespace instrument
{
	// What one module is and how it is excited, whichever module it was: values by parameter id without the module's prefix.
	struct ModuleSound
	{
		std::string name;
		std::map<std::string, float> values;
		std::string category{}; // of the factory's
		bool operator==(const ModuleSound &other) const { return values == other.values; }
	};
}
