// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/MouthHand.h"
#include "core/player/speech/VowelMap.h"

namespace instrument
{
	namespace
	{
		constexpr double TOGETHER = 0.06; // s: fingers that land within that meant one thing (estimate)
		constexpr unsigned bit(int which) { return 1u << which; }
		constexpr unsigned OF_THE_CORDS = bit(MouthKey::Breath) | bit(MouthKey::Draw);
	}

	Syllable MouthHand::of(bool consonant, bool vowel) const
	{
		Syllable made;
		if (consonant && shut != MouthTable::NONE)
			made.before[0] = {static_cast<std::int8_t>(shut), puffed};
		if (vowel && open != MouthTable::NONE)
			made.vowels[0] = {static_cast<std::int8_t>(open), false, false, placed, between};
		return made;
	}

	// One key is its vowel; several, the place between them all.
	void MouthHand::choose()
	{
		const int count = vowels.size();
		if (count == 0)
			return;
		const auto &table = MouthTable::all();
		const int last = vowels[count - 1];
		placed = count > 1 || dragged == last;
		if (count > 1)
		{
			int across = 0, down = 0;
			for (int i = 0; i < count; ++i)
			{
				const auto one = vowels[i] == dragged ? spot : VowelMap::spotOf(table.vowel(vowels[i], false));
				across += one.across;
				down += one.down;
			}
			between = {static_cast<std::uint8_t>(across / count), static_cast<std::uint8_t>(down / count)};
		}
		else
			between = spot;
		open = nasal() ? table.vowel(last, true) : placed ? VowelMap::nearest(between) : table.vowel(last, false);
	}

	// The mouth opens on its vowel.
	void MouthHand::sing(Moves &moves, double velocity)
	{
		choose();
		shut = MouthTable::NONE;
		moves.add({MouthMove::What::Say, of(false, true), false, -1, velocity});
	}

	void MouthHand::close(Moves &moves, bool again)
	{
		const auto stroke = MouthTable::strokeOf(fresh, ways);
		const int sound = MouthTable::all().soundOf(stroke);
		if (again && sound == shut && stroke.puffed == puffed)
			return;
		puffed = stroke.puffed;
		// Unless it was already that of the vowel that sounds.
		if (nose() && (vowels.size() == 0 || sinceNose < TOGETHER))
			hummed = true;
		// A vowel that came a little before its consonant still comes after it.
		const bool opened = shut == MouthTable::NONE && vowels.size() != 0 && sinceOpen < TOGETHER;
		shut = sound;
		moves.add({MouthMove::What::Say, of(true, opened), again || opened, -1, 0.0});
		if (opened)
			shut = MouthTable::NONE;
	}

	bool MouthHand::holds(int key) const
	{
		const auto [role, which] = MouthTable::keyOf(key);
		const auto among = [](const HeldKeys &keys, int one)
		{
			for (int i = 0; i < keys.size(); ++i)
				if (keys[i] == one)
					return true;
			return false;
		};
		switch (role)
		{
		case MouthKey::Role::Place: return (places & bit(which)) != 0;
		case MouthKey::Role::Way: return (ways & bit(which)) != 0;
		case MouthKey::Role::Vowel: return among(vowels, which);
		default: return among(notes, key);
		}
	}

	MouthHand::Moves MouthHand::press(int key, double velocity, const VowelSpot *there)
	{
		Moves moves;
		const auto [role, which] = MouthTable::keyOf(key);
		const bool corrects = (fresh != 0 || throat) && (shut != MouthTable::NONE || sinceOpen < TOGETHER);
		switch (role)
		{
		case MouthKey::Role::Note:
			notes.press(key, velocity);
			moves.add({MouthMove::What::Sing, says(), false, key, velocity});
			break;
		case MouthKey::Role::Vowel:
			if (there != nullptr && dragged == which) // the finger only goes on
				velocity = 0.0;
			else
				sinceOpen = 0.0;
			dragged = there != nullptr ? which : dragged == which ? MouthTable::NONE : dragged;
			if (there != nullptr)
				spot = *there;
			vowels.press(which, velocity);
			sing(moves, velocity);
			break;
		case MouthKey::Role::Place:
			if (!corrects)
				fresh = 0;
			throat = false;
			places |= bit(which);
			fresh |= bit(which);
			close(moves, corrects);
			break;
		case MouthKey::Role::Way:
			ways |= bit(which);
			if (which == MouthKey::Nose)
			{
				hummed = false;
				sinceNose = 0.0;
			}
			if (corrects)
				close(moves, true);
			else if ((bit(which) & OF_THE_CORDS) != 0)
			{
				throat = true;
				fresh = 0;
				close(moves, false);
			}
			else if (which == MouthKey::Nose && vowels.size() != 0 && shut == MouthTable::NONE)
				sing(moves, 0.0);
			break;
		}
		return moves;
	}

	MouthHand::Moves MouthHand::lift(int key)
	{
		Moves moves;
		const auto [role, which] = MouthTable::keyOf(key);
		bool opens = false;
		const bool vowelled = nasal();
		switch (role)
		{
		case MouthKey::Role::Note:
			if (!notes.lift(key))
				return moves;
			if (notes.size() != 0)
				moves.add({MouthMove::What::Leave, {}, false, key, 0.0});
			break;
		case MouthKey::Role::Vowel:
			if (!vowels.lift(which))
				return moves;
			if (dragged == which)
				dragged = MouthTable::NONE;
			opens = vowels.size() != 0 && shut == MouthTable::NONE;
			break;
		case MouthKey::Role::Place:
			places &= ~bit(which);
			if ((fresh & bit(which)) == 0)
				return moves;
			fresh &= ~bit(which);
			opens = fresh == 0 && shut != MouthTable::NONE;
			break;
		case MouthKey::Role::Way:
			ways &= ~bit(which);
			opens = throat && (ways & OF_THE_CORDS) == 0 && shut != MouthTable::NONE;
			throat = throat && (ways & OF_THE_CORDS) != 0;
			if (which == MouthKey::Nose)
				hummed = false;
			if (which == MouthKey::Nose && vowelled && vowels.size() != 0 && shut == MouthTable::NONE)
				opens = true;
			else if (!opens)
				return moves;
			break;
		}
		if (opens && (vowels.size() != 0 || notes.size() != 0))
			sing(moves, 0.0);
		else if (opens)
			shut = MouthTable::NONE;
		if (!sounding())
			moves.add({MouthMove::What::Rest, {}, false, -1, 0.0});
		return moves;
	}
}
