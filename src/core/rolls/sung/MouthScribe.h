// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "models/rolls/SungTouch.hpp"
#include "models/speech/SungWord.hpp"

namespace instrument
{
	// Writes down what a mouth that is played says: each time it opens, a syllable on a note, with the consonants it was shut on just before.
	// A note comes out once it is over, and it is known what ended it. Interface thread.
	class MouthScribe
	{
	public:
		struct Place { double position = 0.0, song = 0.0; }; // quarter notes, as in SungTouch
		struct Note
		{
			Place from, to;
			int key = 60;
			float velocity = 0.5f;
			SungWord word;
			bool startsRewrite = false;
		};
		using Notes = std::vector<Note>;
		Notes add(const SungTouch &touch, double secondsPerQuarter); // those that are over
		Notes finish(Place now); // the take ends there, whatever is held

	private:
		struct Shut { Place from; int key = -1; }; // a mouth shut on that note, from there
		void open(const SungTouch &touch);
		void shut(const SungTouch &touch);
		void begin(const SungTouch &touch, Place now, bool again);
		void closes(Place now);	 // the note that is open is over
		void hum(Place now);	 // the consonants held so long that they are notes
		void rest(Place now);
		void emit();
		double since(Place from, Place now) const { return (now.song - from.song) * tempo; } // s
		static void append(Syllable::Group &group, const Syllable::Sound &sound);

		Notes out;
		std::optional<Note> now, last; // the one that sounds; the one before, which may still be given its end
		bool glides = false; // the one that sounds only began because its vowel moved
		bool joined = false; // nothing was silent since the last one
		bool rewrites = false;
		Syllable::Group consonants{}, voiced{}; // voiced: the vowel that sounds
		std::vector<Shut> held; // where the voice went while the mouth was shut, empty when it is not
		Place closed;			// the last consonant
		float velocity = 0.5f;
		double tempo = 0.5;
	};
}
