// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <array>
#include <bitset>
#include "widgets/keys/HeldKey.h"
#include "widgets/rolls/phrase/PhraseRoll.h"
#include "widgets/shell/UiContext.h"

// The piano at the left of the notes, a row for each key, all as high: it names them, plays under the mouse, and each key goes
// down and lights up when its note is played, by the phrase or by a hand. The wheel moves the rows, with Ctrl it shows more or fewer.
class PhraseKeys final : public juce::Component, public juce::SettableTooltipClient
{
public:
	PhraseKeys(UiContext &context, PhraseRoll &roll, PhraseSheet &sheet);

	void advance(double elapsedSeconds); // once per refresh of the window
	float down(int note) const { return keys[static_cast<std::size_t>(note)].down; } // 1 while it is played, then back to 0
	juce::Rectangle<float> rowOf(int note) const;
	juce::Rectangle<float> keyOf(int note) const; // a black one is on its row, a white one goes on beside them

	juce::String getTooltip() override; // what the scale of the module does to the key under the mouse, first
	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	void press(int note, float velocity);
	void chooseNames();
	int keyAt(juce::Point<float> position) const;
	void paintKey(juce::Graphics &g, int note) const;
	struct Key
	{
		float down = 0.0f, struck = 0.0f; // struck: just now
		double since = -1.0;			  // where the note of the phrase that holds it starts
	};

	UiContext &ui;
	PhraseRoll &roll;
	PhraseSheet &sheet;
	HeldKey hand;
	std::array<Key, 128> keys;
	std::bitset<128> held;
	std::bitset<128> named; // where the rows are too low for every name: the Cs, then the notes of the phrase that have room
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseKeys)
};
