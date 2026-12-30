// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// Chance that is the same each time it is asked the same thing: a groove finds its own choices again in each bar, and a project its own
	// rhythm in each rendering.
	struct SeededChance
	{
		std::uint64_t seed = 0;

		double operator()(int place, int question) const // 0 to 1
		{
			// The mixer of SplitMix64 (Steele, Lea and Flood, "Fast Splittable Pseudorandom Number Generators", 2014).
			std::uint64_t z = seed + 0x9E3779B97F4A7C15ull * (1u + static_cast<std::uint64_t>(place) * 64u + static_cast<std::uint64_t>(question));
			z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
			z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
			return static_cast<double>((z ^ (z >> 31)) >> 11) * 0x1.0p-53;
		}
	};
}
