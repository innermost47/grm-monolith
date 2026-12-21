// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"

namespace instrument
{
	// A zero signature follows the host. One triplet divides a denominator unit into three.
	struct SequencerGrid
	{
		static constexpr int signature(int n, int d) { return n * 100 + d; }
		static constexpr int common = 404;
		int meter = common;
		bool triplets = false;

		constexpr int numerator() const { return meter / 100; }
		constexpr int denominator() const { return meter % 100; }
		constexpr int division() const { return triplets ? 3 : 16 / denominator(); }
		constexpr int count() const { return numerator() * division(); }
		constexpr double barQuarters() const { return 4.0 * numerator() / denominator(); }
		constexpr double quarters() const { return 4.0 / (denominator() * division()); }
		// Group compound meters by threes. For asymmetric bars use pairs and a final three.
		constexpr int groupOf(int step) const
		{
			const int unit = step / division();
			const int n = numerator();
			if (denominator() < 8 || n < 4)
				return unit;
			if (n % 3 == 0)
				return unit / 3;
			return unit == n - 1 && n % 2 ? unit / 2 - 1 : unit / 2;
		}
		constexpr bool startsGroup(int step) const { return step == 0 || groupOf(step) != groupOf(step - 1); }
		// Never split a beat across pages, including the two dotted beats of 6/8.
		constexpr int pageEnd(int first) const
		{
			if (count() - first <= SEQ_STEPS)
				return count();
			int end = first + SEQ_STEPS;
			while (end > first && !startsGroup(end))
				--end;
			return end;
		}
		static constexpr bool valid(int id)
		{
			const int d = id % 100;
			return id >= 100 && id < 1700 && (d == 2 || d == 4 || d == 8 || d == 16)
				&& SequencerGrid{id}.count() <= SEQ_CAPACITY;
		}
	};
}
