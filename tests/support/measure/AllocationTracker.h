// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>

namespace grmtest
{
	// Counts heap allocations made by the calling thread between begin() and end().
	// Backed by replacements of the global operator new in AllocationTracker.cpp.
	class AllocationTracker
	{
	public:
		static void begin();
		static std::size_t end();
	};
}
