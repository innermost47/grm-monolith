// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <functional>
#include <optional>
#include <tuple>
#include "models/window/SlotOffer.hpp"
#include "widgets/dice/DrawMenu.h"
#include "widgets/shell/IconButton.h"
#include "widgets/dice/KeyChoice.h"
#include "widgets/feel/FeelOrnament.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/sequencer/SlotMenu.h"

// What is done to the pattern a track shows, under its keys: copy it, paste over it, clone it, draw its notes at random, clear it; whether the dice of the sequencer throw it too;
// whether the track follows the others, and what that adds to it, to keep;
// the key they are drawn in and what they listen to; then move all of it by an octave or a semitone. Where there is no room for a row, those above it stay.
class PatternTools final : public juce::Component, private FrameClock::Listener
{
public:
	PatternTools(UiContext &context, int module);

	~PatternTools() override;

	std::function<void(SlotMenu::Act)> onAct;
	std::function<void(int semitones)> onTranspose;
	std::function<void()> onDice, onKeep;
	// A drum has no key; the notes of a track that plays by itself are out of sight and do not move; who is drawn with this track.
	void allow(const SlotOffer &offer, bool draws, bool inKey, bool moves, const juce::String &followers);
	void setTurning(bool on); // the dice throw at every loop
	void offerKeep(int strokes, int accents, bool asRoll); // that Feel has added, that it has struck another way; whether the track has to be a roll to hold them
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
	IconButton joins; // the dice of the sequencer throw it
	ParamIcon feel;
	IconButton keep; // what Feel adds, in the score
	std::optional<std::tuple<int, int, bool>> offered; // strokes, accents, whether they need a roll
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PatternTools)
};
