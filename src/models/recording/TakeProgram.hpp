// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/recording/TakeFades.hpp"

namespace instrument
{
	// What is heard of a take, from its first frame to its last. Never changed once it is made: whoever plays it keeps it.
	struct TakeProgram
	{
		struct Part
		{
			std::int64_t from = 0, to = 0;
			bool silent = false;
		};
		std::vector<Part> parts;
		TakeFades fades;
		std::int64_t loopFrom = 0, loopTo = 0; // in what is heard; no loop when they are equal

		std::int64_t length() const
		{
			std::int64_t all = 0;
			for (const auto &part : parts)
				all += part.to - part.from;
			return all;
		}
		bool loops(std::int64_t at) const { return loopTo > loopFrom && at < loopTo; }
	};
}
