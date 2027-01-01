// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "core/rolls/sung/SongText.h"
#include "core/rolls/tongue/SongDicer.h"
#include "widgets/rolls/phrase/PhraseSheet.h"
#include "widgets/rolls/voice/SongDicePanel.h"
#include "widgets/knobs/Segments.h"
#include "widgets/rolls/voice/SongField.h"
#include "widgets/rolls/voice/SongKeys.h"
#include "widgets/rolls/voice/SongLine.h"
#include "widgets/shell/UiContext.h"

// The words of a voice roll as a page, to read, to write or to paste: a bar, a line. The syllable that is sung is lit, and the page goes with it
// unless Follow is off.
class SongPage final : public juce::Component
{
public:
	SongPage(UiContext &context, PhraseSheet &phraseSheet);

	void setModule(int module);
	void advance(bool playing);
	void write(int line = 0); // the whole page, the caret on that line
	bool isWriting() const { return field.isVisible(); }

	std::function<void(std::size_t note)> onNote; // the one that sings the syllable that was clicked

	void resized() override;
	void paint(juce::Graphics &g) override;

private:
	void rebuild();
	void place();
	bool fits() const; // the list has room over what is under it: else they scroll together
	void away();
	void keep(const juce::StringArray &typed);
	void choose(int place);
	void read(instrument::Spelling as); // the whole song, by another spelling
	void roll(bool newTongue, int line, const std::function<void(instrument::SongDice &)> &before = {}); // other words, on one line or on every one
	void more(bool newTongue, const std::function<void(instrument::SongDice &)> &before = nullptr); // lines, under those that are there
	instrument::SongDicer::Time time() const;
	void choose(const std::function<void(instrument::SongDice &)> &change, bool thrown); // a setting of the dice, and another verse with it
	std::shared_ptr<const instrument::Tongue> nearestTongue() const; // that this track already speaks elsewhere
	double bar() const { return sheet.grid().barQuarters(); }

	UiContext &ui;
	PhraseSheet &sheet;
	int module = -1;
	instrument::PhraseBank::Shared told;
	instrument::PatternId shown{0, 0, 0};
	instrument::SongText text;
	juce::Component page;
	juce::Viewport window;
	std::vector<std::unique_ptr<SongLine>> lines;
	SongField field;
	juce::TextButton pen{"Write"};
	Segments spelling{"Read as", {"Any letters", "French", "English"}};
	std::unique_ptr<SongKeys> keys;
	std::unique_ptr<SongDicePanel> dice;
	juce::Rectangle<int> hint;
	int lit = -1, coming = -1;
	bool settled = false; // every line has its padlock
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SongPage)
};
