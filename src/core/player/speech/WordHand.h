// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/midi/HeldKeys.h"
#include "core/player/speech/MouthHand.h"
#include "models/speech/KeyText.hpp"

namespace instrument
{
	// The fingers of someone who sings a text that is written: a key, a syllable, at the height of the key. Audio thread.
	class WordHand
	{
	public:
		static constexpr int NONE = -1;
		struct Rules
		{
			bool ties = true;	 // a key taken before the other is left holds its vowel
			bool several = false; // each key has a voice of its own
		};
		MouthHand::Moves press(int key, double velocity, const KeyText *text, const Rules &rules);
		MouthHand::Moves lift(int key);
		bool holds(int key) const;
		int note() const { return notes.size() != 0 ? notes[notes.size() - 1] : NONE; } // the last one held
		bool advance(double seconds); // true once, when a silence has lasted long enough to end the line
		void rest(const KeyText *text); // the end of the line is left unsaid
		void go(int syllable) { next = syllable; }
		void drop(); // every key; the song and the silence go on

		int now() const { return notes.size() != 0 ? saying : NONE; } // of the text
		int coming() const { return next; }
		bool tied() const { return holding; } // the last key only held the vowel of the one before

	private:
		HeldKeys notes; // that are down, the last one last
		Syllable words; // that is being said
		int saying = NONE, next = 0;
		bool holding = false;
		double sincePressed = 10.0, sinceQuiet = 0.0; // s
	};
}
