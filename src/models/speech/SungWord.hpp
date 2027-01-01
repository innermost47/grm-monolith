// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "models/speech/Syllable.hpp"

namespace instrument
{
	// What a note sings: a syllable as it is read, and the sounds the mouth makes of it.
	struct SungWord
	{
		static constexpr int MOST_LINES = 512; // of a song

		std::string text;	// UTF-8, as it was typed
		Syllable sounds;
		bool joins = false;	 // the word goes on with the next note
		bool holds = false;	 // no syllable of its own: the vowel of the note before goes on
		bool chosen = false; // the artist has touched the sounds: they are no longer a first reading
		float stress = 0.0f; // 0 to 1: more breath, the melody stays where it is
		int line = 0;		 // of the song, while it waits for a note: a bar, a line
		bool parted = false; // it joins, but the end of its word waits for a note: the next note is not its own

		bool none() const { return text.empty() && !holds && sounds.silent(); }
		bool operator==(const SungWord &o) const { return text == o.text && sounds == o.sounds && joins == o.joins && holds == o.holds && chosen == o.chosen && stress == o.stress && line == o.line && parted == o.parted; }
	};
}
