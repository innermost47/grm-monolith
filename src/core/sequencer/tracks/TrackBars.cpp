// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/tracks/TrackBars.h"
#include "core/sequencer/PatternBank.h"

namespace instrument
{
	void TrackBars::set(SequencerData &data, int track, int bars)
	{
		auto &pattern = data.patterns.write(data.shown(track));
		const int count = juce::jlimit(1, most(data), bars);
		if (pattern.bars.exchange(count) != count && pattern.lentBars.load() && count == 1)
			pattern.configured.store(true);
	}

	void TrackBars::copy(SequencerData &data, int track, int from, int to)
	{
		const int steps = data.grid().barSteps();
		auto &all = data.steps(track);
		for (int s = 0; s < steps; ++s)
			PatternBank::write(PatternBank::read(all[static_cast<size_t>(from * steps + s)]), all[static_cast<size_t>(to * steps + s)]);
	}

	int TrackBars::repeat(SequencerData &data, int track, int bar)
	{
		const int last = count(data, track);
		if (last >= most(data))
			return bar;
		for (int b = last; b > bar; --b)
			copy(data, track, b - 1, b);
		set(data, track, last + 1);
		return bar + 1;
	}

	void TrackBars::remove(SequencerData &data, int track, int bar)
	{
		const int last = count(data, track) - 1;
		if (last < 1 || bar < 0 || bar > last)
			return;
		// Rotate the removed bar into the first inactive slot.
		set(data, track, last);
		if (bar == last)
			return;
		auto &all = data.steps(track);
		const int steps = data.grid().barSteps();
		for (int s = 0; s < steps; ++s)
		{
			const auto at = [&](int b) -> StepState & { return all[static_cast<size_t>(b * steps + s)]; };
			const auto removed = PatternBank::read(at(bar));
			for (int b = bar; b < last; ++b)
				PatternBank::write(PatternBank::read(at(b + 1)), at(b));
			PatternBank::write(removed, at(last));
		}
	}
}
