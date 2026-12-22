// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PhraseRecorder.h"

namespace instrument
{
	void PhraseRecorder::arm(int track)
	{
		// The queue belongs to the reader here: what a former take left is forgotten.
		PhraseTouch left;
		while (pull(left))
		{
		}
		wanted.store(track, std::memory_order_release);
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

	void PhraseRecorder::watch(int track, double position, double song)
	{
		if (track != armed() || position < 0.0)
		{
			if (track == recording)
				recording = -1;
			return;
		}
		const auto &row = knobs[static_cast<std::size_t>(track)];
		const bool starting = recording != track;
		recording = track;
		lastPosition = position;
		lastSong = song;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			const auto i = static_cast<std::size_t>(t);
			if (row[i] == nullptr)
				continue;
			const float value = row[i]->load(std::memory_order_relaxed);
			if (starting)
				moved[i] = song - 2.0 * PHRASE_TOUCH_QUARTERS;
			else if (value != seen[i])
			{
				moved[i] = song;
				push({t, position, song, value, 0});
			}
			seen[i] = value;
		}
	}

	void PhraseRecorder::key(int note, float velocity)
	{
		if (recording >= 0)
			push({LfoNone, lastPosition, lastSong, velocity, note});
	}
}
