// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/MidiDeck.h"
#include "core/NoteDice.h"

namespace instrument
{
	// The dice thrown by pads: once a hit, or at every loop from a hit to the next one, just before the loop turns, so that its first note
	// is already a new one. On the thread of the interface, window or not.
	class DicePads
	{
	public:
		DicePads(GrmMonolithAudioProcessor &owner, MidiDeck &itsDeck) : processor(owner), deck(itsDeck) {}
		void advance(); // several times within LEAD
		bool isTurning(int button) const { return at(button).turning; } // it throws at every loop
		void stop(int button) { at(button).turning = false; }
		void stopAll(); // what they drew is being taken back

	private:
		struct Dice
		{
			bool turning = false, thrown = false; // for the loop to come
			unsigned waiting = 0;				  // hits, while a hand holds something
			int series = 0;
			double last = 0.0;
		};
		struct Turn
		{
			double place = 0.0;
			bool ends = false; // nearly
			bool plays = false;
		};
		static constexpr double LEAD = 0.06; // s
		DrawPlan planOf(int button) const;
		void act(int button);
		bool isDue(int button);
		Turn turnOf(int button) const;
		Dice &at(int button) { return dice[static_cast<std::size_t>(button)]; }
		const Dice &at(int button) const { return dice[static_cast<std::size_t>(button)]; }
		GrmMonolithAudioProcessor &processor;
		MidiDeck &deck;
		std::array<Dice, midibutton::Arm> dice;
		int series = 0;
	};
}
