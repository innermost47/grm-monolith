// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/PatternHold.h"

namespace instrument
{
	template <class Act>
	void PatternHold::each(Act act)
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (only == EVERY_TRACK || only == t)
				act(t, (*held)[static_cast<std::size_t>(t)]);
	}

	PatternHold::PatternHold(const SequencerData &data, int track) : held(data.held), only(track)
	{
		each([&data](int t, auto &one)
		{
			if (one.hands++ == 0)
				one.pattern.store(data.shown(t).index());
		});
	}

	PatternHold::~PatternHold()
	{
		each([](int, auto &one)
		{
			if (--one.hands == 0)
				one.pattern.store(-1);
		});
	}
}
