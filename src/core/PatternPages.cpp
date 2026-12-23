// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PatternPages.h"
#include "core/PatternBank.h"

namespace instrument
{
	bool PatternPages::canAdd(const SequencerData &data)
	{
		const auto grid = data.grid();
		return grid.barCount() < grid.mostBars();
	}

	void PatternPages::copy(SequencerData &data, int from, int to)
	{
		const int steps = data.grid().barSteps();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (int s = 0; s < steps; ++s)
				PatternBank::write(PatternBank::read(data.steps(t)[static_cast<size_t>(from * steps + s)]), data.steps(t)[static_cast<size_t>(to * steps + s)]);
	}

	void PatternPages::empty(SequencerData &data, int bar)
	{
		const int steps = data.grid().barSteps();
		for (int t = 0; t < SEQ_TRACKS; ++t)
			for (int s = 0; s < steps; ++s)
				SequencerData::resetStep(data.steps(t)[static_cast<size_t>(bar * steps + s)], t);
	}

	int PatternPages::add(SequencerData &data)
	{
		const int bars = data.grid().barCount();
		if (!canAdd(data))
			return bars - 1;
		empty(data, bars);
		data.patterns[data.editedPattern.load()].bars.store(bars + 1);
		return bars;
	}

	int PatternPages::repeat(SequencerData &data, int bar)
	{
		if (!canAdd(data))
			return bar;
		const int last = data.grid().barCount();
		data.patterns[data.editedPattern.load()].bars.store(last + 1);
		for (int b = last; b > bar; --b)
			copy(data, b - 1, b);
		return bar + 1;
	}

	void PatternPages::remove(SequencerData &data, int bar)
	{
		const int bars = data.grid().barCount();
		if (bars <= 1)
			return;
		for (int b = bar; b + 1 < bars; ++b)
			copy(data, b + 1, b);
		data.patterns[data.editedPattern.load()].bars.store(bars - 1);
		empty(data, bars - 1);
	}
}
