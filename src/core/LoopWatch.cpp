// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LoopWatch.h"
#include <utility>

namespace instrument
{
	LoopTurn LoopWatch::ofScene(const SequencerData &data)
	{
		const int step = data.currentStep.load();
		return {static_cast<double>(step), step == data.grid().count() - 1, step >= 0};
	}

	LoopTurn LoopWatch::ofBar(const SequencerData &data)
	{
		const int step = data.currentStep.load(), bar = data.grid().barSteps();
		return {static_cast<double>(step % bar), step % bar == bar - 1, step >= 0};
	}

	LoopTurn LoopWatch::ofTrack(const SequencerData &data, int track)
	{
		const auto id = data.shown(track);
		if (!data.hears(id))
			return {};
		if (!data.phrases.enabled(id))
		{
			const int step = data.stepOf(track);
			return {static_cast<double>(step), step == data.trackGrid(id).count() - 1, step >= 0};
		}
		const auto phrase = data.phrases.get(id);
		const double place = data.phrasePositions[static_cast<std::size_t>(track)].load();
		if (phrase == nullptr || !phrase->looping() || place < 0.0)
			return {};
		return {place, phrase->loopEnd - place <= LEAD * data.displayedTempo() / SECONDS_PER_MINUTE, true};
	}

	void LoopWatch::restart(const LoopTurn &now)
	{
		told = now.ends;
		last = now.place;
	}

	bool LoopWatch::due(const LoopTurn &now)
	{
		if (!now.plays)
		{
			restart({});
			return false;
		}
		const bool turned = now.place < std::exchange(last, now.place), missed = turned && !told;
		if (turned && !now.ends)
			told = false;
		if (!missed && (!now.ends || told))
			return false;
		told = now.ends;
		return true;
	}
}
