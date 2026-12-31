// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/speech/MouthKey.hpp"

namespace instrument
{
	// All a mouth can do, by where and how: twelve places from the lips to the cords, the seven keys and what lies between two of them.
	class MouthTable
	{
	public:
		enum Row { Shut, ByNose, Hiss, Near, Aside, Trill, Pull, ROWS };
		static constexpr int COLUMNS = 12, CORDS = COLUMNS - 1, NONE = -1;
		struct Cell { int silent = NONE, sung = NONE; }; // of SpokenSounds
		struct Stroke
		{
			int column = NONE, row = Shut;
			bool sung = false, puffed = false;
		};
		static const MouthTable &all(); // worked out at the first call: never by the audio first
		const Cell &at(int row, int column) const { return cells[row][column]; }
		static MouthKey keyOf(int note);
		int vowel(int which, bool nose) const { return vowels[which][nose ? 1 : 0]; }
		int vowelKey(int sound) const; // the one of those that says it, by the nose too, or NONE
		// `places`, `ways`: the fingers that are down, one bit each.
		static Stroke strokeOf(unsigned places, unsigned ways);
		// The sound of a stroke or, where a mouth has none, the nearest it has.
		int soundOf(const Stroke &stroke) const;
		// Where a sound is, and the fingers that make it: to show it.
		Stroke find(int sound) const;
		static unsigned placesOf(const Stroke &stroke);
		static unsigned waysOf(const Stroke &stroke);

	private:
		MouthTable();
		Cell cells[ROWS][COLUMNS];
		int vowels[MouthKey::VOWELS][2];
	};
}
