// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <cstdint>

namespace instrument
{
	struct AttackMoment
	{
		double start = -1.0, end = -1.0, quarter = -1.0;
		float strength = 0.0f;
		int key = -1;
		double lifted = -1.0; // the finger may leave before the pedal
	};

	// One audio writer. The display skips an update if another attack arrives while reading.
	struct AttackTrace
	{
		std::atomic<std::uint64_t> revision{0};
		std::atomic<double> start{-1.0}, end{-1.0}, quarter{-1.0}, lifted{-1.0};
		std::atomic<float> strength{0.0f};
		std::atomic<int> key{-1};

		void publish(const AttackMoment &value)
		{
			++revision;
			start.store(value.start);
			quarter.store(value.quarter);
			end.store(value.end);
			strength.store(value.strength);
			key.store(value.key);
			lifted.store(value.lifted);
			++revision;
		}

		AttackMoment read() const
		{
			const auto stamp = revision.load();
			AttackMoment value{start.load(), end.load(), quarter.load(), strength.load(), key.load(), lifted.load()};
			return stamp % 2 || stamp != revision.load() ? AttackMoment{} : value;
		}
	};
}
