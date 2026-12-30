// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include "core/engine/CoreConstants.hpp"
#include "core/mix/InputConstants.hpp"

namespace instrument
{
	// The last seconds of Feel, for the eye. One audio writer, any number of readers, no lock: whoever opens the view late sees all
	// that happened.
	class FeelHistory
	{
	public:
		static constexpr int RATE = 10, SPAN = 40, COLUMNS = RATE * SPAN; // columns per second, seconds
		static constexpr int SOURCES = SEQ_TRACKS + input::COUNT, ENERGIES = SEQ_TRACKS + 1;

		struct Moment
		{
			std::array<float, SOURCES> push{}, presence{}; // 0 to 1, usual at the middle
			std::array<bool, SOURCES> written{};		   // the score speaks, not a hand
			std::array<float, ENERGIES> energy{}, reserve{}; // of each track, then of the ensemble
		};

		void clear()
		{
			first.store(count.load(std::memory_order_relaxed), std::memory_order_release);
		}
		void write(const Moment &moment)
		{
			const auto at = count.load(std::memory_order_relaxed);
			auto &column = columns[static_cast<std::size_t>(at % COLUMNS)];
			for (int s = 0; s < SOURCES; ++s)
			{
				column[PUSH + s].store(moment.push[s], std::memory_order_relaxed);
				column[PRESENCE + s].store(moment.written[s] ? -moment.presence[s] : moment.presence[s], std::memory_order_relaxed);
			}
			for (int t = 0; t < ENERGIES; ++t)
			{
				column[ENERGY + t].store(moment.energy[t], std::memory_order_relaxed);
				column[RESERVE + t].store(moment.reserve[t], std::memory_order_relaxed);
			}
			count.store(at + 1, std::memory_order_release);
		}

		std::int64_t end() const { return count.load(std::memory_order_acquire); }
		// Whether that column is still there, and belongs to this Play.
		bool holds(std::int64_t at) const { return at >= first.load(std::memory_order_acquire) && at < end() && at > end() - COLUMNS; }
		Moment read(std::int64_t at) const
		{
			const auto &column = columns[static_cast<std::size_t>(at % COLUMNS)];
			Moment moment;
			for (int s = 0; s < SOURCES; ++s)
			{
				const float present = column[PRESENCE + s].load(std::memory_order_relaxed);
				moment.push[s] = column[PUSH + s].load(std::memory_order_relaxed);
				moment.written[s] = present < 0.0f;
				moment.presence[s] = std::abs(present);
			}
			for (int t = 0; t < ENERGIES; ++t)
			{
				moment.energy[t] = column[ENERGY + t].load(std::memory_order_relaxed);
				moment.reserve[t] = column[RESERVE + t].load(std::memory_order_relaxed);
			}
			return moment;
		}

	private:
		static constexpr int PUSH = 0, PRESENCE = SOURCES, ENERGY = 2 * SOURCES, RESERVE = ENERGY + ENERGIES, ROWS = RESERVE + ENERGIES;
		std::array<std::array<std::atomic<float>, ROWS>, COLUMNS> columns{};
		std::atomic<std::int64_t> count{0}, first{0};
	};
}
