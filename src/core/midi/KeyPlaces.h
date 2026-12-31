// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_core/juce_core.h>

namespace instrument
{
	enum class KeyLayout { System, Qwerty, Azerty, Qwertz, Count }; // saved with the application: new ones at the end

	// The keys of a computer that play, by their place under the hand: the middle row is the white keys of a piano, the one over it the
	// black ones. What is printed on them depends on the country.
	class KeyPlaces
	{
	public:
		static constexpr int NOTES = 18; // from C, in semitones
		enum Place { LowerOctave = NOTES, HigherOctave, Softer, Louder, COUNT };
		static constexpr const char *LAYOUT_NAMES[static_cast<int>(KeyLayout::Count)] = {"As the system says", "QWERTY", "AZERTY", "QWERTZ"};

		explicit KeyPlaces(KeyLayout layout);
		int placeOf(int keyCode) const; // -1 for a key that does not play
		// As the system knows it, which is not always a capital.
		juce::juce_wchar letter(int place) const { return letters[static_cast<std::size_t>(place)]; }

	private:
		std::array<juce::juce_wchar, COUNT> letters{};
	};
}
