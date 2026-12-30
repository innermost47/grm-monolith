// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AutoDice.h"
#include <algorithm>
#include <utility>
#include "PluginProcessor.h"

namespace instrument
{
	AutoDice::Tracks AutoDice::thrown() const { return NoteDice(processor).playing(); }

	// A blank track has something to play at once.
	void AutoDice::start()
	{
		auto &data = processor.getSequencerData();
		series = processor.edits().newSeries();
		bars = next = 0;
		waiting = 0;
		bar.restart(LoopWatch::ofBar(data));
		Tracks blank;
		for (const int track : thrown())
			if (!data.isEdited(data.shown(track)))
				blank.push_back(track);
		draw(blank);
	}

	void AutoDice::draw(const Tracks &tracks)
	{
		if (tracks.empty())
			return;
		const NoteDice notes(processor);
		notes.roll(notes.these(tracks), series);
	}

	void AutoDice::turn()
	{
		const auto all = thrown();
		const int count = static_cast<int>(all.size()), drawn = (count + 1) / 2;
		for (int i = 0; i < drawn; ++i)
		{
			const int track = all[static_cast<std::size_t>((next + i) % count)];
			pending[static_cast<std::size_t>(track)] = processor.getSequencerData().shown(track);
			waiting |= 1u << track;
			loops[static_cast<std::size_t>(track)].restart({LoopWatch::ofTrack(processor.getSequencerData(), track).place});
		}
		next = count > 0 ? (next + drawn) % count : 0;
	}

	void AutoDice::advance()
	{
		auto &data = processor.getSequencerData();
		sounded = data.isHeard();
		if (const auto loaded = data.diceSession.load(); session != loaded)
		{
			session = loaded;
			hand.forget();
			running = data.diceAuto.load();
			series = processor.edits().newSeries();
			bars = next = waiting = 0;
			bar.restart(LoopWatch::ofBar(data));
		}
		if (!data.diceAuto.load())
		{
			running = false;
			return;
		}
		const bool busy = processor.edits().isBusy() || processor.take().isOn(); // a hand, or a take: the bars go by, the throws wait
		if (!running && busy)
			return;
		if (!std::exchange(running, true))
			start();
		if (!sounded)
			bars = 0;
		if (bar.due(LoopWatch::ofBar(data)) && ++bars >= data.diceEvery.load())
		{
			bars = 0;
			turn();
		}
		Tracks due;
		for (int t = 0; t < place::SEATED; ++t)
			if ((waiting >> t & 1u) != 0 && loops[static_cast<std::size_t>(t)].due(LoopWatch::ofTrack(data, t)) && !busy)
			{
				waiting &= ~(1u << t);
				if (const auto all = thrown(); pending[static_cast<std::size_t>(t)] == data.shown(t) && std::find(all.begin(), all.end(), t) != all.end()) // a hand may have written there since
					due.push_back(t);
			}
		draw(due);
	}
}
