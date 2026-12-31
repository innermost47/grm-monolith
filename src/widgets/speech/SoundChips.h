// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/speech/SungSound.hpp"
#include "models/speech/Syllable.hpp"
#include "widgets/shell/UiContext.h"

// The sounds of one syllable, side by side. A click chooses one; an empty place, before the vowel or after it, takes the next consonant.
class SoundChips final : public juce::Component, public juce::SettableTooltipClient
{
public:
	using Part = instrument::SungSound::Part;
	struct Place
	{
		Part part = Part::Vowel;
		int index = 0;
		bool operator==(const Place &o) const { return part == o.part && index == o.index; }
	};
	explicit SoundChips(juce::Colour colour);

	void show(const instrument::Syllable *syllable, Place chosen); // nullptr: nothing is
	void light(int sound); // that is heard, or -1
	std::function<void(Place place)> onChoose;
	juce::Rectangle<float> boundsOf(Place place) const;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;

	static const instrument::Syllable::Group &group(const instrument::Syllable &syllable, Part part);
	static instrument::Syllable::Group &group(instrument::Syllable &syllable, Part part) { return const_cast<instrument::Syllable::Group &>(group(std::as_const(syllable), part)); }

private:
	struct Chip { Place place; int sound; bool puffed, drawn, empty; juce::Rectangle<float> area; };
	std::vector<Chip> chips() const;

	const juce::Colour ink;
	instrument::Syllable said;
	bool there = false;
	Place chosen;
	int lit = -1;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SoundChips)
};
