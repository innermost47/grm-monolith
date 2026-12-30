// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The steps of a track, or of a whole scene: their bars, and how each is divided. A zero signature follows the host. One
	// triplet divides a denominator unit into three.
	struct SequencerGrid
	{
		static constexpr int signature(int n, int d) { return n * 100 + d; }
		static constexpr int common = 404;
		int meter = common;
		bool triplets = false;
		int bars = 1;

		constexpr int numerator() const { return meter / 100; }
		constexpr int denominator() const { return meter % 100; }
		constexpr int division() const { return triplets ? 3 : 16 / denominator(); }
		constexpr int barSteps() const { return numerator() * division(); }
		constexpr int mostBars() const { return barSteps() * SEQ_MAX_BARS <= SEQ_CAPACITY ? SEQ_MAX_BARS : SEQ_CAPACITY / barSteps(); }
		constexpr int barCount() const { return bars < 1 ? 1 : bars; }
		constexpr int count() const { return barCount() * barSteps(); }
		constexpr int barOf(int step) const { return step / barSteps(); }
		constexpr double barQuarters() const { return 4.0 * numerator() / denominator(); }
		constexpr double sceneQuarters() const { return barCount() * barQuarters(); }
		constexpr double quarters() const { return 4.0 / (denominator() * division()); }
		// Which bar stands this far from its first one.
		int barAt(double fromFirst) const
		{
			const auto bar = static_cast<int>(std::llround(fromFirst / barQuarters()) % barCount());
			return bar < 0 ? bar + barCount() : bar;
		}
		// In its bar. Group compound meters by threes. For asymmetric bars use pairs and a final three.
		constexpr int groupOf(int step) const
		{
			const int unit = step % barSteps() / division();
			const int n = numerator();
			if (denominator() < 8 || n < 4)
				return unit;
			if (n % 3 == 0)
				return unit / 3;
			return unit == n - 1 && n % 2 ? unit / 2 - 1 : unit / 2;
		}
		constexpr bool startsGroup(int step) const { return step % barSteps() == 0 || groupOf(step) != groupOf(step - 1); }
		// How strong its place is: 0 the bar, 1 a beat, 2 half of it, 3 the rest.
		constexpr int strength(int step) const
		{
			const int inBar = step % barSteps(), inUnit = inBar % division();
			return inBar == 0 ? 0 : startsGroup(step) ? 1 : inUnit == 0 || 2 * inUnit == division() ? 2 : 3;
		}
		// Never split a beat across pages, including the two dotted beats of 6/8, nor join two bars.
		constexpr int pageEnd(int first) const
		{
			const int barEnd = (barOf(first) + 1) * barSteps();
			if (barEnd - first <= SEQ_STEPS)
				return barEnd;
			int end = first + SEQ_STEPS;
			while (end > first && !startsGroup(end))
				--end;
			return end;
		}
		constexpr int pageCount() const
		{
			int pages = 0;
			for (int start = 0; start < count(); start = pageEnd(start))
				++pages;
			return pages;
		}
		constexpr int pageStart(int page) const
		{
			int start = 0;
			while (page-- > 0)
				start = pageEnd(start);
			return start;
		}
		constexpr int pageOf(int step) const
		{
			int page = 0;
			for (int end = pageEnd(0); end <= step && end < count(); end = pageEnd(end))
				++page;
			return page;
		}
		constexpr bool operator==(const SequencerGrid &o) const { return meter == o.meter && triplets == o.triplets && bars == o.bars; }
		constexpr bool operator!=(const SequencerGrid &o) const { return !(*this == o); }
		static constexpr bool valid(int id)
		{
			const int d = id % 100;
			return id >= 100 && id < 1700 && (d == 2 || d == 4 || d == 8 || d == 16)
				&& SequencerGrid{id}.barSteps() <= SEQ_BAR_CAPACITY;
		}
	};
}
