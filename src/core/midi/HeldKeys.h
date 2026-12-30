// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <array>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The keys down on one module, oldest first: what a legato returns to when the last one is lifted.
	class HeldKeys
	{
	public:
		void press(int key, double velocity)
		{
			lift(key);
			keys[static_cast<size_t>(count++)] = key;
			velocities[static_cast<size_t>(key)] = velocity;
		}
		// False when the key was not down.
		bool lift(int key)
		{
			const auto last = std::remove(keys.begin(), keys.begin() + count, key);
			const int left = static_cast<int>(last - keys.begin());
			const bool held = left < count;
			count = left;
			return held;
		}
		void clear() { count = 0; }
		int size() const { return count; }
		int operator[](int index) const { return keys[static_cast<size_t>(index)]; }
		// How hard the key was struck, even once lifted.
		double velocity(int key) const { return velocities[static_cast<size_t>(key)]; }

	private:
		std::array<int, MIDI_KEY_COUNT> keys{};
		std::array<double, MIDI_KEY_COUNT> velocities{};
		int count = 0;
	};
}
