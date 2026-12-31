// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/MouthTable.h"
#include <cstdlib>
#include <initializer_list>
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr const char *NO = nullptr;
		struct Signs { const char *silent, *sung; };
		// The signs of the phonetic alphabet, without the cords and with them. Lips; lip and teeth; teeth; ridge; behind it; tongue curled; behind it and
		// palate; palate; soft palate; uvula; throat; cords.
		constexpr Signs SIGNS[MouthTable::ROWS][MouthTable::COLUMNS] = {
			{{"p", "b"}, {NO, NO}, {"t\xcc\xaa", "d\xcc\xaa"}, {"t", "d"}, {NO, NO}, {"\xca\x88", "\xc9\x96"}, {NO, NO}, {"c", "\xc9\x9f"}, {"k", "\xc9\xa1"}, {"q", "\xc9\xa2"}, {NO, NO}, {NO, "\xca\x94"}},
			{{NO, "m"}, {NO, "\xc9\xb1"}, {NO, "n\xcc\xaa"}, {NO, "n"}, {NO, NO}, {NO, "\xc9\xb3"}, {NO, NO}, {NO, "\xc9\xb2"}, {NO, "\xc5\x8b"}, {NO, "\xc9\xb4"}, {NO, NO}, {NO, NO}},
			{{"\xc9\xb8", "\xce\xb2"}, {"f", "v"}, {"\xce\xb8", "\xc3\xb0"}, {"s", "z"}, {"\xca\x83", "\xca\x92"}, {"\xca\x82", "\xca\x90"}, {"\xc9\x95", "\xca\x91"}, {"\xc3\xa7", "\xca\x9d"}, {"x", "\xc9\xa3"}, {"\xcf\x87", "\xca\x81"}, {"\xc4\xa7", "\xca\x95"}, {"h", "\xc9\xa6"}},
			{{NO, "w"}, {NO, "\xca\x8b"}, {NO, NO}, {NO, "\xc9\xb9"}, {NO, NO}, {NO, "\xc9\xbb"}, {NO, NO}, {NO, "j"}, {NO, "\xc9\xb0"}, {NO, NO}, {NO, NO}, {NO, NO}},
			{{NO, NO}, {NO, NO}, {NO, NO}, {"\xc9\xac", "l"}, {NO, NO}, {NO, "\xc9\xad"}, {NO, NO}, {NO, "\xca\x8e"}, {NO, "\xca\x9f"}, {NO, NO}, {NO, NO}, {NO, NO}},
			{{NO, "\xca\x99"}, {NO, NO}, {NO, NO}, {NO, "r"}, {NO, NO}, {NO, "\xc9\xbd"}, {NO, NO}, {NO, NO}, {NO, NO}, {NO, "\xca\x80"}, {NO, NO}, {NO, NO}},
			{{NO, "\xc9\x93"}, {NO, NO}, {NO, NO}, {NO, "\xc9\x97"}, {NO, NO}, {NO, "\xe1\xb6\x91"}, {NO, NO}, {NO, "\xca\x84"}, {NO, "\xc9\xa0"}, {NO, "\xca\x9b"}, {NO, NO}, {NO, NO}},
		};
		// From the lips forward to the throat behind, the keys of each column, one bit each.
		constexpr unsigned KEYS[MouthTable::COLUMNS] = {0b1, 0b11, 0b10, 0b100, 0b1100, 0b1000, 0b11000, 0b10000, 0b100000, 0b1100000, 0b1000000, 0};
		// The white keys go from the back of the mouth to its front, the lips round then spread; the black ones are between.
		constexpr const char *VOWELS[MouthKey::VOWELS][2] = {
			{"u", "\xc5\xa9"}, {"o", "\xc3\xb5"}, {"\xc9\x94", "\xc9\x94\xcc\x83"}, {"a", "\xc3\xa3"}, {"\xc9\x9b", "\xc9\x9b\xcc\x83"}, {"e", "\xe1\xba\xbd"}, {"i", "\xc4\xa9"},
			{"\xc5\x93", "\xc5\x93\xcc\x83"}, {"\xc3\xb8", "\xc5\x93\xcc\x83"}, {"y", "\xc4\xa9"}};
		constexpr MouthKey::Role P = MouthKey::Role::Place, W = MouthKey::Role::Way, V = MouthKey::Role::Vowel;
		constexpr MouthKey KEY[] = {{P, 0}, {W, MouthKey::Voice}, {P, 1}, {W, MouthKey::Nose}, {P, 2}, {P, 3}, {W, MouthKey::Narrow}, {P, 4}, {W, MouthKey::Sides}, {P, 5}, {W, MouthKey::Roll}, {P, 6},
									{V, 0}, {W, MouthKey::Breath}, {V, 1}, {W, MouthKey::Draw}, {V, 2}, {V, 3}, {V, 7}, {V, 4}, {V, 8}, {V, 5}, {V, 9}, {V, 6}};
		constexpr bool has(unsigned ways, MouthKey::Way way) { return (ways >> way & 1u) != 0; }
	}

	MouthTable::MouthTable()
	{
		const auto sound = [](const char *sign) { return sign == nullptr ? NONE : SpokenSounds::find(sign); };
		for (int row = 0; row < ROWS; ++row)
			for (int column = 0; column < COLUMNS; ++column)
				cells[row][column] = {sound(SIGNS[row][column].silent), sound(SIGNS[row][column].sung)};
		for (int v = 0; v < MouthKey::VOWELS; ++v)
			for (int nose = 0; nose < 2; ++nose)
				vowels[v][nose] = sound(VOWELS[v][nose]);
	}

	const MouthTable &MouthTable::all()
	{
		static const MouthTable table;
		return table;
	}

	MouthKey MouthTable::keyOf(int note) { return note >= MouthKey::FIRST && note < MouthKey::SINGS ? KEY[note - MouthKey::FIRST] : MouthKey{}; }

	int MouthTable::vowelKey(int sound) const
	{
		for (int nose = 0; nose < 2; ++nose)
			for (int v = 0; v < MouthKey::VOWELS; ++v)
				if (vowels[v][nose] == sound)
					return v;
		return NONE;
	}

	MouthTable::Stroke MouthTable::strokeOf(unsigned places, unsigned ways)
	{
		Stroke made;
		made.column = CORDS;
		// Two neighbours are what lies between them; of others, the one nearest the lips.
		if (places != 0)
		{
			int first = 0;
			while ((places >> first & 1u) == 0)
				++first;
			const unsigned both = 0b11u << first;
			const unsigned keys = (places & both) == both ? both : 1u << first;
			made.column = 0;
			while (made.column < CORDS && KEYS[made.column] != keys)
				++made.column;
			if (made.column == CORDS) // nothing lies there of its own
			{
				made.column = 0;
				while (KEYS[made.column] != 1u << first)
					++made.column;
			}
		}
		const bool breath = has(ways, MouthKey::Breath);
		if (made.column == CORDS) // the cords alone: a breath, or shut
			made.row = has(ways, MouthKey::Draw) ? Shut : Hiss;
		else if (has(ways, MouthKey::Draw))
			made.row = Pull;
		else if (has(ways, MouthKey::Nose))
			made.row = ByNose;
		else if (has(ways, MouthKey::Roll))
			made.row = Trill;
		else if (has(ways, MouthKey::Sides))
			made.row = has(ways, MouthKey::Narrow) ? Near : Aside;
		else
			made.row = has(ways, MouthKey::Narrow) ? Hiss : Shut;
		const bool alwaysSung = made.row == ByNose || made.row == Trill || made.row == Near || made.row == Pull || (made.row == Aside && !breath);
		made.sung = has(ways, MouthKey::Voice) || alwaysSung || (made.column == CORDS && made.row == Shut);
		made.puffed = made.row == Shut && breath && made.column != CORDS;
		return made;
	}

	int MouthTable::soundOf(const Stroke &stroke) const
	{
		int best = NONE, far = 1000;
		for (int row = 0; row < ROWS; ++row)
			for (int column = 0; column < COLUMNS; ++column)
				for (const bool sung : {false, true})
				{
					const int sound = sung ? cells[row][column].sung : cells[row][column].silent;
					// Another place is nearer than another voice, another voice nearer than another way.
					const int off = 2 * std::abs(column - stroke.column) + (sung != stroke.sung ? 5 : 0) + (row != stroke.row ? 40 : 0);
					if (sound != NONE && off < far)
					{
						best = sound;
						far = off;
					}
				}
		return best;
	}

	MouthTable::Stroke MouthTable::find(int sound) const
	{
		for (int row = 0; row < ROWS && sound != NONE; ++row)
			for (int column = 0; column < COLUMNS; ++column)
				if (cells[row][column].silent == sound || cells[row][column].sung == sound)
					return {column, row, cells[row][column].sung == sound, false};
		return {};
	}

	unsigned MouthTable::placesOf(const Stroke &stroke) { return stroke.column == NONE ? 0u : KEYS[stroke.column]; }

	unsigned MouthTable::waysOf(const Stroke &stroke)
	{
		if (stroke.column == NONE)
			return 0;
		unsigned ways = stroke.puffed ? 1u << MouthKey::Breath : 0u;
		if (stroke.column == CORDS)
			return 1u << MouthKey::Breath | (stroke.row == Shut ? 1u << MouthKey::Draw : stroke.sung ? 1u << MouthKey::Voice : 0u);
		if (stroke.sung && (stroke.row == Shut || stroke.row == Hiss))
			ways |= 1u << MouthKey::Voice;
		if (stroke.row == Aside && !stroke.sung)
			ways |= 1u << MouthKey::Breath;
		constexpr unsigned OF[ROWS] = {0, 1u << MouthKey::Nose, 1u << MouthKey::Narrow, 1u << MouthKey::Narrow | 1u << MouthKey::Sides, 1u << MouthKey::Sides, 1u << MouthKey::Roll, 1u << MouthKey::Draw};
		return ways | OF[stroke.row];
	}
}
