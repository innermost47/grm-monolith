// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <map>
#include "IconButton.h"
#include "MenuPill.h"
#include "PhraseCurve.h"
#include "PhraseKeys.h"
#include "PhraseRoll.h"
#include "TrackKnobs.h"

// The phrase of a track in its lane, where the steps would be: its notes, or the curve of one knob, written there as in the
// roll. A menu says which; the rest stays behind, faint. A piano names the notes; the wheel, the fingers, two bars and two buttons
// move and zoom.
class LanePhrase final : public juce::Component, private juce::ScrollBar::Listener, private FrameClock::Listener
{
public:
	LanePhrase(UiContext &context, int track, TrackKnobs::ControlOf controls, instrument::SequenceClipboard &clipboard);
	~LanePhrase() override;

	std::function<void(int target)> onOpen; // the whole roll is asked for, with this curve, or NOTE_LANE
	void write(int target);					// a curve, or the notes
	int getTarget() const { return target; }
	void follow();			   // the pattern its track shows, before anything is done to it
	void look(double from);		// from this moment on, as closely as now
	void setLength(double quarters);
	const PhraseSheet &getSheet() const { return sheet; }
	PhraseBoard &board();
	void act(instrument::ClipAct act, bool all); // on the bars in sight, notes and curves, or on the whole phrase
	void setFraming(bool on) { sheet.framing = on; }

	void paintOverChildren(juce::Graphics &g) override;
	void resized() override;
	void visibilityChanged() override;

private:
	void frame(double elapsedSeconds) override;
	void load();
	void refresh();
	void chooseTarget();
	void zoom(int way); // both ways at once
	void scrollBarMoved(juce::ScrollBar *bar, double start) override;
	bool isWhole() const;

	UiContext &ui;
	instrument::SequencerData &data;
	const int track;
	int target = instrument::NOTE_LANE;
	instrument::PatternId shown;
	std::map<instrument::PatternId, instrument::PhraseView> views;
	TrackKnobs knobs;
	PhraseSheet sheet;
	PhraseRoll roll;
	PhraseKeys keys;
	PhraseCurve curve;
	juce::ScrollBar along{false}, up{true};
	IconButton open, closer, further, fit;
	MenuPill what{"Written here"};
	juce::String readout;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LanePhrase)
};
