// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// What a new project can start from: an instrument of a factory preset in each module, or nothing.
	struct ProjectStart
	{
		struct Instrument
		{
			const char *preset = nullptr; // nullptr: the first module starts on, the others off
			int module = 0;				  // of that preset
		};
		const char *name;
		const char *tells;
		std::array<Instrument, NUM_MODULES> instruments;
	};

	class ProjectStarts
	{
	public:
		static const std::vector<ProjectStart> &all(); // the empty one first
		// Side by side in the room, from left to right.
		static constexpr float PANS[NUM_MODULES] = {-0.6f, -0.2f, 0.2f, 0.6f};
	};
}
