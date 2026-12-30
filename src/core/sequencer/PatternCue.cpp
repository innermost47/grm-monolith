// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/PatternCue.h"
#include <cmath>

namespace instrument
{
	void PatternCue::tell(int track) const { data.heard[static_cast<std::size_t>(track)].store(pattern(track).index(), std::memory_order_relaxed); }

	void PatternCue::enter(int scene, double origin)
	{
		if (scene == current)
			return;
		current = scene;
		start = origin;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			tracks[static_cast<std::size_t>(t)] = {scene < 0 ? 0 : data.chosen(scene, t).pattern, origin, false};
			tell(t);
			if (scene < 0)
				data.places[static_cast<std::size_t>(t)].store(-1, std::memory_order_relaxed);
		}
	}

	unsigned PatternCue::turn(double ppq, bool bar)
	{
		if (current < 0)
			return 0;
		const bool live = data.liveMode.load();
		unsigned changed = 0;
		for (int t = 0; t < SEQ_TRACKS; ++t)
		{
			auto &track = tracks[static_cast<std::size_t>(t)];
			if (const int wanted = data.chosen(current, t).pattern; (bar || !live) && wanted != track.pattern)
			{
				track = live ? Track{wanted, ppq, true} : Track{wanted, start, false};
				changed |= 1u << t;
				tell(t);
			}
			else if (track.alone && ppq < track.origin)
				track = {track.pattern, start, false};
		}
		return changed;
	}

	int PatternCue::place(int track, int sceneStep, double ppq) const
	{
		const auto grid = data.trackGrid(pattern(track));
		const int count = grid.count();
		const auto &one = tracks[static_cast<std::size_t>(track)];
		if (!one.alone)
			return sceneStep % count;
		const auto since = std::llround((ppq - one.origin) / grid.quarters());
		return static_cast<int>((since % count + count) % count);
	}

	SequencerGrid PatternCue::grid(int scene) const
	{
		auto patterns = data.chosenIn(scene);
		if (scene == current)
			for (int t = 0; t < SEQ_TRACKS; ++t)
				patterns[static_cast<std::size_t>(t)] = pattern(t);
		return data.grid(patterns);
	}
}
