// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <string>
#include <vector>
#include "widgets/shell/IconButton.h"

// One line of a song, to read: its number, its syllables, the one that is sung and the one the keys say next. A click chooses a syllable, two write.
class SongLine final : public juce::Component, public juce::SettableTooltipClient
{
public:
	struct Piece
	{
		std::string text; // UTF-8
		bool joins = false, holds = false, waits = false; // holds: the vowel before goes on; waits: no note has it
		int place = -1; // of SongText::all(), or -1 for a vowel that goes on
		bool operator==(const Piece &o) const { return text == o.text && joins == o.joins && holds == o.holds && waits == o.waits && place == o.place; }
	};
	SongLine(int number, juce::Colour ink);

	void show(std::vector<Piece> pieces);
	void light(int now, int next); // places, or -1
	void keep(bool isKept, bool locked); // the dice leave it alone; nothing can be changed
	bool holds(int place) const;
	int heightFor(int width) const;
	int number() const { return line; }

	std::function<void(int place)> onChoose;
	std::function<void()> onWrite, onKeep, onDice;

	void resized() override;
	void paint(juce::Graphics &g) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;

private:
	struct Laid
	{
		const Piece *piece;
		juce::String text;
		juce::Rectangle<float> area;
	};
	std::vector<Laid> laid(int width) const;
	int placeAt(juce::Point<float> at) const;
	int waiting() const;

	int line;
	juce::Colour ink;
	std::vector<Piece> said;
	int sung = -1, coming = -1;
	IconButton kept, dice;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongLine)
};
