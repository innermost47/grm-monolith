// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <algorithm>
#include "core/modules/PlaceConstants.hpp"
#include "models/midi/DelayedKey.hpp"

namespace instrument
{
	// The keys the places have yet to feel, soonest first. A lift waits as long as its press did, so a short note
	// keeps its length, and the events of one key never overtake each other. No allocation: used on the audio thread.
	class KeyDelay
	{
	public:
		void clear();
		// Each returns false when the module feels the key at once.
		bool press(int module, int key, float velocity, std::int64_t delaySamples);
		bool lift(int module, int key, float velocity);
		// The next event due now, if any.
		bool pop(DelayedKey &event);
		void advance() { ++now; }
		// Once advanced: the samples before the next event, `most` at the most.
		int quiet(int most) const { return count == 0 ? most : static_cast<int>(std::min<std::int64_t>(most, std::max<std::int64_t>(events[0].due - now, 0))); }

	private:
		static constexpr int CAPACITY = 1024;
		bool hold(DelayedKey event, std::int64_t delaySamples);

		std::array<DelayedKey, CAPACITY> events{};
		int count = 0;
		std::int64_t now = 0;
		std::int64_t waited[place::PLAYED][MIDI_KEY_COUNT] = {};	 // by the last press of the key
		std::int64_t lastDue[place::PLAYED][MIDI_KEY_COUNT] = {}; // of the last event of the key
	};
}
