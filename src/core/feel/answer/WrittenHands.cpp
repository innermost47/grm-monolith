// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/WrittenHands.h"

namespace instrument
{
	bool WrittenHands::take(int module, int written, const HandedStroke &stroke)
	{
		for (int i = 0; i < count; ++i)
		{
			auto &slot = slots[static_cast<std::size_t>(i)];
			if (slot.module != module || slot.chord != stroke.chord || slot.key != written)
				continue;
			if (slot.state == State::Struck)
			{
				remove(i);
				return true;
			}
			if (slot.state == State::Expected)
			{
				slot.state = State::Held;
				slot.stroke = stroke;
				slot.key = stroke.key;
				slot.left = slot.later + 1; // the tick of this very sample is still to come
				slot.length = -1;
				return true;
			}
		}
		return false;
	}

	bool WrittenHands::lift(int module, int key, bool chord)
	{
		for (int i = 0; i < count; ++i)
		{
			auto &slot = slots[static_cast<std::size_t>(i)];
			if (slot.module != module || slot.chord != chord || (chord && slot.key != key))
				continue;
			if (slot.state == State::Struck) // what it lets go gave way already
				return true;
			if (slot.state == State::Expected && slot.left <= 2 * slack)
				return slot.owes = true;
			if (slot.state == State::Held && slot.length < 0)
			{
				slot.length = slot.later + 1 - slot.left;
				return true;
			}
		}
		return false;
	}
}
