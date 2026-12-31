// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/drones/DroneHand.h"
#include <algorithm>

namespace instrument
{
	unsigned DroneHand::press(const DronePlay &play, int key)
	{
		unsigned here = 0;
		if (play.on)
			for (std::size_t d = 0; d < play.notes.size(); ++d)
				here |= play.notes[d].there() && play.notes[d].key == key ? 1u << d : 0u;
		const unsigned before = wanted;
		wanted = (wanted & here) == here ? wanted & ~here : wanted | here;
		return before ^ wanted;
	}

	void DroneHand::decide(const DronePlay &play, bool others, double elapsed)
	{
		if (!play.on)
		{
			wanted = 0;
			entered = false;
		}
		else if (play.joins && others)
		{
			if (!entered) // one that its key has silenced since stays silent until the next time
				wanted = (1u << DronePlay::MOST) - 1;
			entered = true;
			alone = 0.0;
		}
		else if (entered && (!play.joins || (alone += elapsed) >= play.after))
		{
			wanted = play.joins ? 0 : wanted;
			entered = false;
		}
	}

	bool DroneHand::holds(const Held &notes, int note) { return note != NONE && std::find(notes.begin(), notes.end(), note) != notes.end(); }

	bool DroneHand::first(const Held &notes, std::size_t at)
	{
		return notes[at] != NONE && std::find(notes.begin(), notes.end(), notes[at]) == notes.begin() + static_cast<std::ptrdiff_t>(at);
	}
}
