// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/BreathMarks.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

namespace instrument
{
	void BreathMarks::arrange(List &marks)
	{
		marks.erase(std::remove_if(marks.begin(), marks.end(), [](const auto &one) { return !(std::isfinite(one.start) && std::isfinite(one.length) && one.end() > 0.0 && one.length > 0.0); }), marks.end());
		for (auto &one : marks)
			if (one.start < 0.0)
				one = {0.0, one.end()};
		std::stable_sort(marks.begin(), marks.end(), [](const auto &a, const auto &b) { return a.start < b.start; });
		List joined;
		for (const auto &one : marks)
			if (!joined.empty() && one.start <= joined.back().end())
				joined.back().length = std::max(joined.back().end(), one.end()) - joined.back().start;
			else
				joined.push_back(one);
		marks = std::move(joined);
	}

	const BreathMark *BreathMarks::at(const List &marks, double position)
	{
		const auto next = std::upper_bound(marks.begin(), marks.end(), position, [](double t, const BreathMark &one) { return t < one.start; });
		return next != marks.begin() && (next - 1)->end() > position ? &*(next - 1) : nullptr;
	}

	double BreathMarks::nextChange(const List &marks, double position)
	{
		if (const auto *now = at(marks, position))
			return now->end();
		const auto next = std::upper_bound(marks.begin(), marks.end(), position, [](double t, const BreathMark &one) { return t < one.start; });
		return next != marks.end() ? next->start : std::numeric_limits<double>::infinity();
	}

	void BreathMarks::erase(List &marks, double from, double to)
	{
		marks.erase(std::remove_if(marks.begin(), marks.end(), [&](const auto &one) { return one.start >= from && one.start < to; }), marks.end());
	}

	BreathMarks::List BreathMarks::from(List &marks, double edge)
	{
		List past;
		std::copy_if(marks.begin(), marks.end(), std::back_inserter(past), [&](const auto &one) { return one.start >= edge; });
		erase(marks, edge, std::numeric_limits<double>::infinity());
		return past;
	}

	BreathMarks::List BreathMarks::copy(const List &marks, double from, double to)
	{
		List part;
		for (const auto &one : marks)
			if (const double start = std::max(one.start, from), end = std::min(one.end(), to); end > start)
				part.push_back({start - from, end - start});
		return part;
	}

	void BreathMarks::paste(List &marks, const List &others, double at, double end)
	{
		List all;
		for (const auto &one : marks)
		{
			if (const double until = std::min(one.end(), at); until > one.start)
				all.push_back({one.start, until - one.start});
			if (const double from = std::max(one.start, end); one.end() > from)
				all.push_back({from, one.end() - from});
		}
		for (auto one : others)
			if (one.start += at; one.start < end)
				all.push_back({one.start, std::min(one.end(), end) - one.start});
		marks = std::move(all);
		arrange(marks);
	}

	void BreathMarks::shift(List &marks, double from, double to, double quarters)
	{
		for (auto &one : marks)
			if (one.start >= from && one.start < to)
				one.start = std::max(0.0, one.start + quarters);
		arrange(marks);
	}
}
