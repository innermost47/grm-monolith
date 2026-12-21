// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>

namespace instrument
{
	// Publish meter, subdivision and standalone tempo as one lock-free value.
	struct PatternTiming
	{
		float tempo = 0.f; // uninitialised until selection
		std::int16_t meter = 0; // follow host
		bool triplets = false;
		bool edited = false;

		bool operator==(const PatternTiming &other) const
		{
			return tempo == other.tempo && meter == other.meter && triplets == other.triplets && edited == other.edited;
		}
	};
	static_assert(std::atomic<PatternTiming>::is_always_lock_free);
}
