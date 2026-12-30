// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include <memory>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/ModularVoice.h"

namespace instrument
{
	// The voices that keys set ringing, a megabyte each: the hands on the keyboard and the tracks of the sequencer draw theirs
	// from the same ones. Audio thread, never allocates.
	class VoiceBank
	{
	public:
		ModularVoice &operator[](int slot) { return slots[static_cast<std::size_t>(slot)]; }
		// The first slot that nobody holds, -1 when there is none.
		int take()
		{
			for (std::size_t slot = 0; slot < taken.size(); ++slot)
				if (!taken[slot])
				{
					taken.set(slot);
					return static_cast<int>(slot);
				}
			return -1;
		}
		void giveBack(int slot) { taken.reset(static_cast<std::size_t>(slot)); }
		int left() const { return static_cast<int>(taken.size() - taken.count()); }
		// How much they may ask of it, when the last blocks took this share of the time they had.
		void ease(double load) { allowed = juce::roundToInt(VOICE_WORK * juce::jlimit(LEAST_VOICE_WORK, 1.0, 1.0 - (load - EASY_LOAD) / (1.0 - EASY_LOAD))); }
		bool isFull(int asked) const { return asked >= allowed || left() <= SPARE_VOICES; }
		// What those that are not on their way out ask of the processor together (ModularVoice::work).
		int work() const
		{
			int asked = 0;
			for (std::size_t slot = 0; slot < taken.size(); ++slot)
				if (taken[slot] && !slots[slot].isFading())
					asked += slots[slot].work();
			return asked;
		}

	private:
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::bitset<VOICE_POOL_SIZE> taken;
		int allowed = VOICE_WORK;
	};
}
