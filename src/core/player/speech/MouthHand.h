// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/midi/HeldKeys.h"
#include "core/player/speech/MouthTable.h"
#include "models/speech/MouthMove.hpp"

namespace instrument
{
	// The fingers of someone whose piano is a mouth: a consonant shuts it for as long as its key is down, a vowel opens it, a note carries the
	// voice. Nothing is known of what comes next, so nothing waits: each finger more only corrects what the others have begun. Audio thread.
	class MouthHand
	{
	public:
		// What the mouth has to do now, at most this many things for one key.
		static constexpr int MOST_MOVES = 3;
		struct Moves
		{
			std::array<MouthMove, MOST_MOVES> all{};
			int count = 0;
			void add(const MouthMove &move) { all[static_cast<std::size_t>(count++)] = move; }
			const MouthMove *begin() const { return all.data(); }
			const MouthMove *end() const { return begin() + count; }
		};
		Moves press(int key, double velocity, const VowelSpot *spot = nullptr); // spot: a vowel that is dragged over the map
		Moves lift(int key);
		bool holds(int key) const; // it is down for this hand
		void forget() { *this = {}; }
		void advance(double seconds) { sinceOpen += seconds; sinceNose += seconds; }

		bool busy() const { return places != 0 || ways != 0 || vowels.size() != 0 || notes.size() != 0; }
		int note() const { return notes.size() != 0 ? notes[notes.size() - 1] : MouthTable::NONE; } // the last one held
		Syllable says() const { return of(true, shut == MouthTable::NONE); } // what the mouth holds now
		int consonant() const { return shut; } // the one that is held, or MouthTable::NONE
		int vowel() const { return open; }	   // the last one, heard or not
		unsigned placesDown() const { return places; }
		unsigned waysDown() const { return ways; }

	private:
		bool sounding() const { return shut != MouthTable::NONE || vowels.size() != 0 || notes.size() != 0; }
		bool nose() const { return (ways >> MouthKey::Nose & 1u) != 0; }
		bool nasal() const { return nose() && !hummed; } // the vowel goes by the nose too
		void close(Moves &moves, bool again);
		void sing(Moves &moves, double velocity);
		void choose();
		Syllable of(bool consonant, bool vowel) const;

		HeldKeys vowels, notes; // the keys that are down, the last one last
		unsigned places = 0, fresh = 0, ways = 0; // one bit each; fresh: those of the consonant that is held
		int shut = MouthTable::NONE, open = MouthTable::NONE;
		bool puffed = false, throat = false; // throat: a consonant of the cords alone
		bool placed = false; // the vowel is between those of the keys
		VowelSpot spot, between; // under the finger that drags one, and of what is heard
		int dragged = MouthTable::NONE; // the vowel key whose finger goes over the map
		bool hummed = false; // the nose belongs to a consonant: ma, and not mã, though the key is still down
		double sinceOpen = 1.0, sinceNose = 1.0; // s
	};
}
