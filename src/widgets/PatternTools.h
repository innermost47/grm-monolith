// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include "../models/SlotOffer.hpp"
#include "IconButton.h"
#include "SlotMenu.h"

// What is done to the pattern a track shows, under its keys: copy it, paste over it, clone it, draw its steps at random, clear it; then
// move all of it by an octave or a semitone. Where there is no room for both rows, the first one stays.
class PatternTools final : public juce::Component
{
public:
	explicit PatternTools(int module);

	std::function<void(SlotMenu::Act)> onAct;
	std::function<void(int semitones)> onTranspose;
	std::function<void()> onDice;
	void allow(const SlotOffer &offer, bool stepsPlay); // nothing in a phrase is drawn at random

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int COLUMNS = 5;
	bool hasSecond() const;
	juce::Rectangle<int> cell(int row, int column) const;

	IconButton copy, paste, clone, dice, clear;
	IconButton octaveDown, down, up, octaveUp;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternTools)
};
