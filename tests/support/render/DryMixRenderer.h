// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include <utility>
#include <vector>
#include "models/modules/Model.hpp"

namespace grmtest
{
	// Renders what the engine feeds its room: the dry sum of the modules, before the master gain. Read back from
	// the stems with the master level at its minimum, where the stems' own output stages are transparent, then
	// divided by the master gain. Also returns the solved model, so the room and the master gain can be rebuilt.
	class DryMixRenderer
	{
	public:
		struct Result
		{
			std::vector<double> left, right;
			instrument::Model model;
			bool ok = false;
		};

		static Result render(const std::vector<std::pair<std::string, float>> &overrides, const std::vector<int> &notes,
							 float velocity, double seconds);
	};
}
