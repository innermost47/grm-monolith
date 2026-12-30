// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/KeyDelay.h"
#include <algorithm>

namespace instrument
{
	void KeyDelay::clear()
	{
		count = 0;
		now = 0;
		for (int m = 0; m < place::PLAYED; ++m)
		{
			std::fill_n(waited[m], MIDI_KEY_COUNT, 0);
			std::fill_n(lastDue[m], MIDI_KEY_COUNT, 0);
		}
	}

	bool KeyDelay::press(int module, int key, float velocity, std::int64_t delaySamples)
	{
		waited[module][key - MIDI_NOTE_MIN] = delaySamples;
		return hold({0, module, key, velocity, true}, delaySamples);
	}

	bool KeyDelay::lift(int module, int key, float velocity)
	{
		return hold({0, module, key, velocity, false}, waited[module][key - MIDI_NOTE_MIN]);
	}

	bool KeyDelay::hold(DelayedKey event, std::int64_t delaySamples)
	{
		auto &last = lastDue[event.module][event.key - MIDI_NOTE_MIN];
		event.due = std::max(now + delaySamples, last);
		// An event due now still waits behind those of its key that have not been taken yet.
		const bool queued = std::any_of(events.begin(), events.begin() + count, [&](const DelayedKey &e)
			{ return e.module == event.module && e.key == event.key; });
		if ((event.due <= now && !queued) || count == CAPACITY)
			return false;
		last = event.due;
		const auto end = events.begin() + count;
		const auto place = std::upper_bound(events.begin(), end, event, [](const DelayedKey &a, const DelayedKey &b) { return a.due < b.due; });
		std::move_backward(place, end, end + 1);
		*place = event;
		++count;
		return true;
	}

	bool KeyDelay::pop(DelayedKey &event)
	{
		if (count == 0 || events[0].due > now)
			return false;
		event = events[0];
		std::move(events.begin() + 1, events.begin() + count, events.begin());
		--count;
		return true;
	}
}
