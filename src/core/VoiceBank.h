// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <bitset>
#include <memory>
#include "core/CoreConstants.hpp"
#include "core/ModularVoice.h"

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

	private:
		std::unique_ptr<ModularVoice[]> slots = std::make_unique<ModularVoice[]>(VOICE_POOL_SIZE);
		std::bitset<VOICE_POOL_SIZE> taken;
	};
}
