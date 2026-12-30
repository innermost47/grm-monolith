// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/PeakLadder.h"
#include <algorithm>

namespace instrument
{
	namespace
	{
		constexpr float FULL = 65535.0f;
		constexpr int FINE = 4; // peaks across what is asked, at the least: nothing spreads far from where it was
	}

	PeakLadder::PeakLadder(std::int64_t length, int finest) : frames(length), least(finest)
	{
		for (auto &channel : levels)
			for (int level = 0; level < LEVELS; ++level)
				channel[static_cast<std::size_t>(level)].resize(static_cast<std::size_t>((frames + span(level) - 1) / span(level)));
	}

	std::int64_t PeakLadder::span(int level) const
	{
		std::int64_t each = least;
		for (int i = 0; i < level; ++i)
			each *= STEP;
		return each;
	}

	void PeakLadder::put(int channel, std::int64_t at, float value)
	{
		auto &peak = levels[static_cast<std::size_t>(channel)][0][static_cast<std::size_t>(at / least)];
		peak = std::max(peak, static_cast<std::uint16_t>(FULL * std::min(1.0f, value)));
	}

	void PeakLadder::raise(std::int64_t from, std::int64_t to)
	{
		for (auto &channel : levels)
			for (std::size_t level = 1; level < LEVELS; ++level)
			{
				const auto &fine = channel[level - 1];
				const auto each = span(static_cast<int>(level) - 1);
				const auto last = std::min(fine.size(), static_cast<std::size_t>((to + each - 1) / each));
				for (auto i = static_cast<std::size_t>(from / each); i < last; ++i)
					channel[level][i / STEP] = std::max(channel[level][i / STEP], fine[i]);
			}
	}

	float PeakLadder::highest(int channel, std::int64_t from, std::int64_t to) const
	{
		const auto end = std::min(to, frames);
		from = std::max<std::int64_t>(0, from);
		if (from >= end)
			return 0.0f;
		int level = 0;
		while (level + 1 < LEVELS && FINE * span(level + 1) <= to - from)
			++level;
		const auto &peaks = levels[static_cast<std::size_t>(channel)][static_cast<std::size_t>(level)];
		const auto each = span(level);
		std::uint16_t most = 0;
		for (auto i = from / each; i * each < end; ++i)
			most = std::max(most, peaks[static_cast<std::size_t>(i)]);
		return static_cast<float>(most) / FULL;
	}
}
