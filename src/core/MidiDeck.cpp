// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/MidiDeck.h"
#include "core/SceneBank.h"
#include "core/SceneLaunch.h"
#include "core/TrackLaunch.h"

namespace instrument
{
	// `on`: as it is now. It follows the pad, or each hit turns it over.
	template <class Set>
	void MidiDeck::turn(const midibutton::Press &press, bool on, Set set) const
	{
		if (buttons.triggers(press.button))
			set(press.down);
		else if (press.down)
			set(!on);
	}

	void MidiDeck::press(const midibutton::Press &press, bool rolling, bool hosted, unsigned drones)
	{
		using namespace midibutton;
		const int b = press.button;
		if (b < 0 || press.learned)
			return;
		if (b == Play)
		{
			if (!hosted)
				turn(press, data.isPlaying.load(), [this](bool on) { data.isPlaying.store(on); });
		}
		else if (b == DiceAuto)
			turn(press, data.diceAuto.load(), [this](bool on) { data.diceAuto.store(on); });
		else if (b == WaveRest)
		{
			if (press.down)
				data.waveRest.store(true);
		}
		else if (b >= Slot)
		{
			if (press.down)
				SceneLaunch::pick(data, SceneBank::index(view.sceneBank.load(), b - Slot));
		}
		else if (b >= Bank)
		{
			if (press.down)
				view.sceneBank.store(b - Bank);
		}
		else if (b >= Launch && b < Dice)
		{
			const int track = b - Launch;
			const bool itself = (drones >> track & 1u) != 0;
			turn(press, TrackLaunch::isOn(data, track, rolling, itself), [&](bool on) { TrackLaunch::set(data, track, rolling, itself, on); });
		}
		else if (b >= Join)
		{
			auto &joins = data.tracks[static_cast<std::size_t>(b - Join)].draw.joins;
			turn(press, joins.load(), [&joins](bool on) { joins.store(on); });
		}
		else if (b >= Arm)
		{
			auto &armed = data.tracks[static_cast<std::size_t>(b - Arm)].armed;
			turn(press, armed.load(), [&armed](bool on) { armed.store(on); });
		}
		else
		{
			const auto i = static_cast<std::size_t>(b);
			held[i].store(press.down);
			if (press.down)
				hits[i].fetch_add(1u);
		}
	}

	MidiDeck::Hits MidiDeck::take(int button)
	{
		const auto i = static_cast<std::size_t>(button);
		return {hits[i].exchange(0u), held[i].load()};
	}
}
