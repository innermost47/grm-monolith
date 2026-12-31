// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>

namespace instrument
{
	// One note that is held under a melody, and the key that turns it on and off. -1: none.
	struct DroneNote
	{
		int key = -1, note = -1;
		bool there() const { return note >= 0; }
	};

	// What a module holds when it plays the drones, and when.
	struct DronePlay
	{
		static constexpr int MOST = 4; // a bagpipe has three, a hurdy-gurdy four
		using Notes = std::array<DroneNote, MOST>;
		bool on = false;
		bool joins = false;	   // they enter with whoever plays, and leave after
		double after = 0.0;	   // s
		double strength = 0.7; // of the breath, the bow or the hand that holds them
		Notes notes{};
		bool startsOn(int pressed) const
		{
			for (const auto &one : notes)
				if (on && one.there() && one.key == pressed)
					return true;
			return false;
		}
	};
}
