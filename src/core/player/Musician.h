// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/engine/CoreConstants.hpp"
#include "core/player/Chest.hpp"
#include "core/player/Inhalation.h"
#include "models/winds/BreathReading.hpp"

namespace instrument
{
	// Whoever blows or sings a module: one person, or the singers of a section. Their notes spend their air; between two of them they
	// breathe in as fast as a chest does without strain, faster when they read that the next one is near, then live on the quiet
	// breaths of someone at rest.
	class Musician
	{
	public:
		Chest &chest(int singer) { return people[static_cast<std::size_t>(singer)].chest; }
		void arrive(); // with their lungs full
		// Once in a while, after the notes. `endless`: their air never runs out. `blows`: whether somebody does. `next`: s until the note
		// they read ahead, negative when nothing is written.
		void live(double elapsed, int person, bool blows, bool endless, double next = -1.0);
		BreathReading reading() const { return shown; } // of the first of them

	private:
		struct Person
		{
			Chest chest;
			Inhalation breath;
			bool rested = true; // they have caught their breath
			double turn = 0.0;	// of a quiet breath, 0 to 1 from the end of the one before
			double since = 0.0; // s, without a note
			void rest(double elapsed, double next);
			double full = 0.0; // share of the vital capacity: a section does not breathe all together
			bool blowing = false;
			bool inhaling = false;
		};
		std::array<Person, CHOIR_VOICES> people;
		BreathReading shown;
	};
}
