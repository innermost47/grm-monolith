// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace instrument
{
	// A factory sound: the parameters it changes from the defaults, and where its numbers come from.
	struct FactoryPreset
	{
		std::string name;
		std::string category;
		std::vector<std::pair<std::string, float>> values;
		std::string sources;
	};
}
