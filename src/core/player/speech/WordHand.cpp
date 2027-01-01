// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/WordHand.h"

namespace instrument
{
	namespace
	{
		constexpr double CHORD = 0.04; // s: keys that land within that are one syllable (estimate)
		constexpr double REST = 1.2;   // s: a silence that ends a line (estimate)
	}

	bool WordHand::holds(int key) const
	{
		for (int i = 0; i < notes.size(); ++i)
			if (notes[i] == key)
				return true;
		return false;
	}

	MouthHand::Moves WordHand::press(int key, double velocity, const KeyText *text, const Rules &rules)
	{
		MouthHand::Moves moves;
		const int count = text != nullptr ? static_cast<int>(text->syllables.size()) : 0;
		const auto at = [&](int i) -> const KeyText::Syllable & { return text->syllables[static_cast<std::size_t>(i)]; };
		const bool first = notes.size() == 0, chord = !first && sincePressed < CHORD;
		const bool another = first || (!chord && !rules.ties);
		if (next < 0 || next >= count)
			next = 0;
		if (another)
		{
			saying = count > 0 ? next : NONE;
			words = count > 0 ? at(next).word.sounds : Syllable{};
			next = count > 0 ? (next + 1) % count : 0;
		}
		if (first || !chord)
			sincePressed = 0.0;
		holding = !another && !chord;
		notes.press(key, velocity);
		auto sung = words;
		if (holding)
			sung.before = {};
		moves.add({MouthMove::What::Sing, sung, false, key, velocity});
		if (another && !first && !rules.several) // the voice is there already: it goes to its key, then says what follows
			moves.add({MouthMove::What::Say, words, false, -1, 0.0});
		return moves;
	}

	bool WordHand::advance(double seconds)
	{
		sincePressed += seconds;
		const bool before = sinceQuiet > REST;
		sinceQuiet += seconds;
		return notes.size() == 0 && !before && sinceQuiet > REST;
	}

	void WordHand::rest(const KeyText *text)
	{
		const int count = text != nullptr ? static_cast<int>(text->syllables.size()) : 0;
		while (next > 0 && next < count && !text->syllables[static_cast<std::size_t>(next)].begins)
			++next;
		next = next < count ? next : 0;
	}

	void WordHand::drop()
	{
		if (notes.size() != 0)
			sinceQuiet = 0.0;
		notes = {};
		holding = false;
	}

	MouthHand::Moves WordHand::lift(int key)
	{
		MouthHand::Moves moves;
		if (!notes.lift(key))
			return moves;
		if (notes.size() != 0)
			moves.add({MouthMove::What::Leave, {}, false, key, 0.0});
		else
		{
			sinceQuiet = 0.0;
			moves.add({MouthMove::What::Rest, {}, false, -1, 0.0});
		}
		return moves;
	}
}
