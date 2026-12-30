// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include <vector>
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	// The highest of a sound, 0..1, kept at several distances: whatever stretch is asked for, a few values answer.
	class PeakLadder
	{
	public:
		PeakLadder(std::int64_t frames, int least); // least: frames under the finest peak
		void put(int channel, std::int64_t at, float value); // the highest of what is put under a peak stays
		void raise(std::int64_t from, std::int64_t to);		 // once all of it is put: the levels above
		float highest(int channel, std::int64_t from, std::int64_t to) const;
		std::int64_t block() const { return span(LEVELS - 1); } // frames under the coarsest peak

	private:
		static constexpr int LEVELS = 5, STEP = 8; // each level holds the highest of eight of the one below
		std::int64_t span(int level) const;		   // frames under one of its peaks

		const std::int64_t frames;
		const int least;
		std::array<std::array<std::vector<std::uint16_t>, LEVELS>, recording::CHANNELS> levels;
	};
}
