// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>
#include "IconButton.h"
#include "MenuPill.h"
#include "PhraseCurve.h"
#include "PhraseRoll.h"
#include "TrackKnobs.h"

// The phrase of a track in its lane, where the steps would be: its notes, or the curve of one knob, written there as in the
// roll. A menu says which; the rest stays behind, faint. The wheel and the fingers move and zoom as in the roll.
class LanePhrase final : public juce::Component, private FrameClock::Listener
{
public:
	LanePhrase(UiContext &context, int track, TrackKnobs::ControlOf controls);
	~LanePhrase() override;

	std::function<void(int target)> onOpen; // the whole roll is asked for, with this curve, or NOTE_LANE
	void write(int target);					// a curve, or the notes
	int getTarget() const { return target; }
	const PhraseSheet &getSheet() const { return sheet; }
	PhraseBoard &board();

	void paintOverChildren(juce::Graphics &g) override;
	void resized() override;
	void visibilityChanged() override;

private:
	void frame(double elapsedSeconds) override;
	void load();
	void refresh();
	void chooseTarget();
	bool isWhole() const;

	UiContext &ui;
	instrument::SequencerData &data;
	const int track;
	int pattern = -1, target = instrument::NOTE_LANE;
	std::map<int, instrument::PhraseView> views; // of each pattern
	TrackKnobs knobs;
	PhraseSheet sheet;
	PhraseRoll roll;
	PhraseCurve curve;
	IconButton open, fit;
	MenuPill what{"Written here"};
	juce::String readout;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LanePhrase)
};
