// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/rolls/SongDice.hpp"
#include "widgets/knobs/Segments.h"

// The dice of the words, under them: another tongue, another verse, how its lines rhyme, and whether they change at each turn. It shows what the
// tongue is made of or, when nothing can be rolled, why and what opens it again.
class SongDicePanel final : public juce::Component
{
public:
	explicit SongDicePanel(juce::Colour ink);
	// Every line has its padlock: the dice write under them. Those cannot go further, or the roll has its own: they are shut.
	enum class Shut { Open, Lines, Full, Notes };
	void show(const instrument::SongDice &dice, Shut now, bool hasRoom);

	std::function<void()> onVerse, onTongue, onMore, onBols;
	std::function<void(instrument::RhymeScheme)> onScheme;
	std::function<void(bool)> onRenew;

	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int HEIGHT = 122; // px

private:
	juce::TextButton verse{"Verse"}, tongue{"Tongue"}, more{"More lines"}, renew{"New each turn"}, bols{"Tabla"};
	Segments rhymes{"Rhymes", {"AABB", "ABAB", "AABA"}};
	void explain();
	instrument::SongDice shown;
	Shut shut = Shut::Open;
	bool room = true;
	juce::String sounds, habits;
	juce::Rectangle<int> told;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongDicePanel)
};
