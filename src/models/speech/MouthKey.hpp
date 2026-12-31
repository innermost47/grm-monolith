// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// What a key is when the piano is a mouth: a place where it shuts, from the lips to the throat, a way to do it, a vowel, or a note.
	struct MouthKey
	{
		enum class Role { Note, Place, Way, Vowel };
		enum Way { Voice, Nose, Narrow, Sides, Roll, Breath, Draw, WAYS };
		static constexpr int PLACES = 7, VOWELS = 10;
		static constexpr int FIRST = 36, OPENS = 48, SINGS = 60; // the octave of the places, that of the vowels, then the melody
		Role role = Role::Note;
		int which = 0; // a place from the lips, a Way, or a vowel in the order of the keys
	};
}
