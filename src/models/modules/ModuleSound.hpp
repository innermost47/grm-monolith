// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <string>
#include "models/rolls/RollKind.hpp"

namespace instrument
{
	// What one module is and how it is excited, whichever module it was: values by parameter id without the module's prefix.
	struct ModuleSound
	{
		std::string name;
		std::map<std::string, float> values;
		std::string category{}; // of the factory's
		std::optional<RollKind> roll{}; // its track is written in, which is no part of what is heard
		bool operator==(const ModuleSound &other) const { return values == other.values; }
		// A round trip through a normalized parameter can lose the last digits of a float.
		bool matches(const ModuleSound &played) const
		{
			if (values.size() != played.values.size())
				return false;
			return std::equal(values.begin(), values.end(), played.values.begin(), [](const auto &a, const auto &b)
			{
				return a.first == b.first && std::abs(a.second - b.second) <= 1e-4f * std::max(1.0f, std::abs(a.second));
			});
		}
	};
}
