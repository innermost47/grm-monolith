// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/AutoDice.h"
#include <algorithm>
#include <utility>
#include "PluginProcessor.h"

namespace instrument
{
	AutoDice::Tracks AutoDice::riders() const
	{
		const auto &data = processor.getSequencerData();
		const NoteDice notes(processor);
		Tracks all;
		for (int t = 0; t < place::SEATED; ++t)
			if (data.tracks[static_cast<std::size_t>(t)].draw.wave.load() && notes.canDraw(data.shown(t)))
				all.push_back(t);
		return all;
	}

	// With nobody on the wave, everyone goes. A blank track has something to play at once.
	void AutoDice::start()
	{
		auto &data = processor.getSequencerData();
		series = processor.edits().newSeries();
		bars = next = 0;
		waiting = 0;
		bar.restart(LoopWatch::ofBar(data));
		if (riders().empty())
			for (const int track : NoteDice(processor).playing())
				data.tracks[static_cast<std::size_t>(track)].draw.wave.store(true);
		Tracks blank;
		for (const int track : riders())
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
		wave.turn();
		const auto all = riders();
		const int count = static_cast<int>(all.size()), drawn = wave.starts() ? count : (count + 1) / 2;
		for (int i = 0; i < drawn; ++i)
		{
			const int track = all[static_cast<std::size_t>((next + i) % count)];
			waiting |= 1u << track;
			loops[static_cast<std::size_t>(track)].restart({LoopWatch::ofTrack(processor.getSequencerData(), track).place});
		}
		next = count > 0 ? (next + drawn) % count : 0;
	}

	void AutoDice::advance()
	{
		auto &data = processor.getSequencerData();
		const bool stopped = std::exchange(sounded, data.isHeard()) && !sounded;
		if (data.waveRest.exchange(false) || (stopped && data.waveStops.load()))
			wave.rest();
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
				if (data.tracks[static_cast<std::size_t>(t)].draw.wave.load())
					due.push_back(t);
			}
		draw(due);
	}
}
