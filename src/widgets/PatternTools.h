// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include "../models/SlotOffer.hpp"
#include "DrawMenu.h"
#include "IconButton.h"
#include "KeyChoice.h"
#include "ParamRange.h"
#include "SlotMenu.h"

// What is done to the pattern a track shows, under its keys: copy it, paste over it, clone it, draw its notes at random, clear it; whether the dice of the sequencer throw it too;
// how intense the draw is, whether it rides the wave, and how low;
// the key they are drawn in and what they listen to; then move all of it by an octave or a semitone. Where there is no room for a row, those above it stay.
class PatternTools final : public juce::Component, private FrameClock::Listener
{
public:
	PatternTools(UiContext &context, int module);

	~PatternTools() override;

	std::function<void(SlotMenu::Act)> onAct;
	std::function<void(int semitones)> onTranspose;
	std::function<void()> onDice;
	// A drum has no key; the notes of a track that plays by itself are out of sight and do not move; who is drawn with this track.
	void allow(const SlotOffer &offer, bool draws, bool inKey, bool moves, const juce::String &followers);
	void setTurning(bool on); // the dice throw at every loop
	IconButton &getDice() { return dice; }
	KeyChoice &getKey() { return key; }
	DrawMenu &getRules() { return rules; }

	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	const int track;
	instrument::DrawRules &draw() const;
	static constexpr int COLUMNS = 6, ROWS = 3;
	int rows() const;
	juce::Rectangle<int> cell(int row, int column) const;

	IconButton copy, paste, clone, dice, clear;
	KeyChoice key;
	DrawMenu rules;
	IconButton octaveDown, down, up, octaveUp;
	IconButton wave, joins; // the track rides it; the dice of the sequencer throw it
	ParamRange intensity; // of the draw; on the wave, how low and how high it takes it
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternTools)
};
