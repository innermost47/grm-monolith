// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/SequencerData.h"

namespace instrument
{
	// The bars of a track in the edited pattern: it turns on its own, however long the others are. Interface thread; a bar is
	// written before the track reaches it.
	class TrackBars
	{
	public:
		static int count(const SequencerData &data, int track) { return data.trackGrid(track).barCount(); }
		static int most(const SequencerData &data) { return data.grid().mostBars(); }
		// Those left out keep their steps, and have them when they come back.
		static void set(SequencerData &data, int track, int bars);
		static int repeat(SequencerData &data, int track, int bar); // the same again, right after it; which it is
		static void remove(SequencerData &data, int track, int bar);
		static bool written(const SequencerData &data, int track, int from, int to); // whether a step sounds in these bars

	private:
		static void copy(SequencerData &data, int track, int from, int to);
	};
}
