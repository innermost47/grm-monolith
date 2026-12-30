// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace grmtest
{
	// The parameters of a factory preset (by name) or of any .grmpreset file, upgraded like the plugin does.
	class PresetSound
	{
	public:
		using Values = std::vector<std::pair<std::string, float>>;
		// Empty when the preset cannot be read.
		static Values load(const std::string &nameOrPath);
		static std::vector<std::string> names(); // of every factory preset, in their order
	};
}
