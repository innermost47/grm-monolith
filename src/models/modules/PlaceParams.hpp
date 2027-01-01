// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/feel/answer/TimingConstants.hpp"
#include "models/feel/FeelRange.hpp"

namespace instrument
{
	// What the player settles for a place, whatever sounds there: who plays it, how loud it is and where it stands.
	struct PlaceParams
	{
		bool keyboardEnabled = true; // whether MIDI keyboard notes excite it directly
		bool sequencerEnabled = true;
		bool feel = false; // its written part follows what the others play
		FeelRange feelRange; // and how far
		bool fillsBlank = false; // and it answers them where nothing is written
		int player = 0; // the musician it shares with others (Players), 0 for its own
		int lowKey = MIDI_NOTE_MIN, highKey = MIDI_NOTE_MAX; // its share of the keyboard
		int keyShift = 0; // semitones from the key to the note it plays
		double noteDelay = 0.0; // s between a key and its answer
		bool softerIsLater = false; // the delay grows as the key is struck softer, none at full velocity
		bool stemInRoom = false; // its separate output carries the room
		double outMix = 0.0;
		double pan = 0.0;
		double distance = ROOM_SOURCE_DISTANCE_DEFAULT; // m, from the listener (asked: DirectPathDesign holds it in the room)

		double loose = timing::LOOSE; // how freely a hand puts its strokes beside the grid (HandClock)
		double mirror = 0.0; // how much of the rhythm of the others comes into its own, 1 as a natural musician (FeelMirror)
		double answers = 0.0; // how willingly it answers a phrase that stops dead: 0 never, 1 each time (FeelExchange)
		double heed = 1.0, influence = 1.0; // how much the others move it, how much what it plays moves the others (AttackField)
		double hesitation = 0.0; // how unsure the player is when they play softly, 0 to 1 (HesitantHand)
		double touch = 1.0; // the exponent of the fingers: above 1, a key has to be struck harder for the same note

		bool mouthKeys = false;	  // its keys are the places and the vowels of a mouth, then its notes (MouthKey)
		bool wordKeys = false;	  // each of its keys sings the next syllable of its song (WordHand)
		bool tiesWords = true, restsWords = true; // a key that is tied holds the vowel; after a silence, the next line
		bool holdsDrones = false; // its keys turn them on and off, and play nothing else (DroneHand)
		bool hearsKey(int key) const { return keyboardEnabled && !holdsDrones && key >= lowKey && key <= highKey; }
		bool isPlayed() const { return keyboardEnabled || sequencerEnabled; }
		// The strength of the note that a key struck this hard plays.
		double strengthOf(double struck) const { return touch == 1.0 || struck <= 0.0 ? struck : std::pow(struck, touch); }
		// How long the answer to a key struck this hard waits, in seconds.
		double waitFor(double strength) const { return noteDelay * (softerIsLater ? 1.0 - strength : 1.0); }
	};
}
