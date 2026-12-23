// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/TrackBars.h"
#include "core/PatternBank.h"

namespace instrument
{
	void TrackBars::set(SequencerData &data, int track, int bars)
	{
		data.patterns[data.editedPattern.load()].bars[static_cast<size_t>(track)].store(juce::jlimit(1, most(data), bars));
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

	bool TrackBars::written(const SequencerData &data, int track, int from, int to)
	{
		const int steps = data.grid().barSteps();
		const auto &all = data.steps(track);
		for (int s = from * steps; s < to * steps; ++s)
			if (all[static_cast<size_t>(s)].gate.load())
				return true;
		return false;
	}

	void TrackBars::remove(SequencerData &data, int track, int bar)
	{
		const int last = count(data, track) - 1;
		if (last < 1)
			return;
		for (int b = bar; b < last; ++b)
			copy(data, track, b + 1, b);
		set(data, track, last);
		for (int s = 0, steps = data.grid().barSteps(); s < steps; ++s)
			SequencerData::resetStep(data.steps(track)[static_cast<size_t>(last * steps + s)], track);
	}
}
