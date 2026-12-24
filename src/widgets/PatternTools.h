// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include "../models/SlotOffer.hpp"
#include "DrawMenu.h"
#include "IconButton.h"
#include "KeyChoice.h"
#include "SlotMenu.h"

// What is done to the pattern a track shows, under its keys: copy it, paste over it, clone it, draw its notes at random, clear it;
// the key they are drawn in and what they listen to; then move all of it by an octave or a semitone. Where there is no room for a row, those above it stay.
class PatternTools final : public juce::Component
{
public:
	PatternTools(UiContext &context, int module);

	std::function<void(SlotMenu::Act)> onAct;
	std::function<void(int semitones)> onTranspose;
	std::function<void()> onDice;
	void allow(const SlotOffer &offer, bool draws, bool inKey, const juce::String &followers); // a drum has no key; who is drawn with this track
	KeyChoice &getKey() { return key; }
	DrawMenu &getRules() { return rules; }

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int COLUMNS = 5, ROWS = 3;
	int rows() const;
	juce::Rectangle<int> cell(int row, int column) const;

	IconButton copy, paste, clone, dice, clear;
	KeyChoice key;
	DrawMenu rules;
	IconButton octaveDown, down, up, octaveUp;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternTools)
};
