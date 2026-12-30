// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <unordered_map>

namespace instrument
{
	// Snapshot of every raw parameter value, keyed by parameter id.
	struct Settings
	{
		std::unordered_map<std::string, float> values;

		float get(const std::string &id, float fallback = 0.0f) const
		{
			auto it = values.find(id);
			return (it != values.end()) ? it->second : fallback;
		}

		float operator[](const std::string &id) const
		{
			return get(id, 0.0f);
		}
	};
}
