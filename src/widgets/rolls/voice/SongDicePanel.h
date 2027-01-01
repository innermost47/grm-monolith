// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "models/rolls/SongDice.hpp"
#include "widgets/knobs/Segments.h"

// The dice of the words, under them: another tongue, another verse, how its lines rhyme, and whether they change at each turn. It shows what the
// tongue is made of.
class SongDicePanel final : public juce::Component
{
public:
	explicit SongDicePanel(juce::Colour ink);
	void show(const instrument::SongDice &dice, bool locked);

	std::function<void()> onVerse, onTongue;
	std::function<void(instrument::RhymeScheme)> onScheme;
	std::function<void(bool)> onRenew;

	void paint(juce::Graphics &g) override;
	void resized() override;
	static constexpr int HEIGHT = 122; // px

private:
	juce::TextButton verse{"Verse"}, tongue{"Tongue"}, renew{"New each turn"};
	Segments rhymes{"Rhymes", {"AABB", "ABAB", "AABA"}};
	instrument::SongDice shown;
	juce::String sounds, habits;
	juce::Rectangle<int> told;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongDicePanel)
};
