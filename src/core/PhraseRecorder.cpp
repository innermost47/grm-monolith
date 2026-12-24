// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseRecorder.h"
#include <utility>

namespace instrument
{
	void PhraseRecorder::arm(bool on)
	{
		// The queue belongs to the reader here: what a former take left is forgotten.
		PhraseTouch left;
		while (pull(left))
		{
		}
		taking.store(on, std::memory_order_release);
	}

	bool PhraseRecorder::pull(PhraseTouch &touch)
	{
		const auto scope = fifo.read(1);
		if (scope.blockSize1 == 0)
			return false;
		touch = queue[static_cast<std::size_t>(scope.startIndex1)];
		return true;
	}

	void PhraseRecorder::push(const PhraseTouch &touch)
	{
		const auto scope = fifo.write(1);
		if (scope.blockSize1 > 0)
			queue[static_cast<std::size_t>(scope.startIndex1)] = touch;
	}

	void PhraseRecorder::idle()
	{
		for (auto &track : tracks)
			track.rolling = false;
	}

	void PhraseRecorder::watch(int index, double position, double song, std::uint32_t writes)
	{
		const auto place = static_cast<std::size_t>(index);
		auto &track = tracks[place];
		if (position < 0.0)
		{
			track.rolling = false;
			return;
		}
		const bool starting = !std::exchange(track.rolling, true), told = armed();
		const bool written = writes % 2 != 0 || std::exchange(track.writes, writes) != writes;
		track.position = position;
		track.song = song;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (knobs[place][i] == nullptr)
				continue;
			const float value = knobs[place][i]->load(std::memory_order_relaxed);
			const bool inHand = held[place][i].load(std::memory_order_relaxed), turned = value != track.seen[i] && !written;
			track.seen[i] = value;
			if (starting)
			{
				track.moved[i] = song - 2.0 * PHRASE_TOUCH_QUARTERS;
				track.told[i] = track.moved[i];
				if (!inHand)
					continue;
			}
			if (!turned && !inHand)
				continue;
			track.moved[i] = song;
			// A knob held still goes on telling where it is.
			if (told && ((turned && !starting) || song - track.told[i] >= PHRASE_STEP_QUARTERS || song < track.told[i]))
			{
				track.told[i] = song;
				push({t, position, song, value, 0, index});
			}
		}
	}

	void PhraseRecorder::key(int note, float velocity, unsigned modules)
	{
		auto &pressed = down[static_cast<std::size_t>(note & 127)];
		const unsigned wanted = listening.load(std::memory_order_relaxed) & modules;
		const unsigned told = velocity > 0.0f ? wanted : std::exchange(pressed, 0u);
		if (!armed())
		{
			pressed = 0u;
			return;
		}
		if (velocity > 0.0f)
			pressed |= wanted;
		for (int t = 0; t < SEQ_TRACKS; ++t)
			if (const auto &track = tracks[static_cast<std::size_t>(t)]; (told >> t & 1u) != 0 && track.rolling)
				push({LfoNone, track.position, track.song, velocity, note, t});
	}
}
