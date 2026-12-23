// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <map>
#include "IconButton.h"
#include "InstrumentName.h"
#include "PhraseCurve.h"
#include "PhraseCurveHead.h"
#include "PhraseKeys.h"
#include "PhraseRoll.h"
#include "PhraseSheet.h"
#include "RollPicker.h"
#include "MenuPill.h"
#include "NumberDrag.h"
#include "Segments.h"
#include "TrackKnobs.h"
#include "UiContext.h"

// A track of the sequencer over its full width: its notes on a piano roll and, under them, a curve for each knob it moves.
// Whatever is drawn is in the project at once. The curves play over the steps as well as over the phrase.
class PhraseEditor final : public juce::Component, private juce::ScrollBar::Listener, private FrameClock::Listener
{
public:
	PhraseEditor(UiContext &context, TrackKnobs::ControlOf controls);
	~PhraseEditor() override;

	void open(int track, int curve = instrument::NOTE_LANE); // with this curve in view; a track that never had a phrase starts from its steps
	void close();
	bool isOpen() const { return isVisible(); }
	int openedTrack() const { return track; }
	void showCurve(int target); // brings it under the eyes

	std::function<void()> onClose, onResize; // onResize: it asks for the room of the view, or gives it back

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct Lane
	{
		std::unique_ptr<PhraseCurve> board;
		std::unique_ptr<PhraseCurveHead> head;
	};
	void frame(double elapsedSeconds) override;
	void scrollBarMoved(juce::ScrollBar *, double start) override;
	void load(int pattern);
	void chooseRoll(bool choosing);
	void remember();
	void refresh();		 // the sheet changed
	void followSteps(); // the notes of a track that plays its steps are its steps
	void playPhrase(bool on);
	void listCurves();	 // which are shown
	void placeCurves();
	void fillKnobs();	 // the menu that opens a curve
	void fillShapes(juce::PopupMenu &menu, int target, int firstId) const;
	void chooseShape(int target, juce::Component &from);
	void applyShape(int target, int index);
	void setLength(double quarters); // asks first when notes would go
	void pullLength(int bars, bool done);
	instrument::Phrase resized(instrument::Phrase phrase, double quarters) const;
	int room() const; // for how many curves
	instrument::ControlView control(int target) const { return trackKnobs.control(target); }

	UiContext &ui;
	instrument::SequencerData &data;
	TrackKnobs trackKnobs;
	int track = 0, pattern = -1;
	std::map<std::pair<int, int>, instrument::PhraseView> views;
	std::vector<int> shown; // the curves under the notes, from the top
	std::array<instrument::ControlView, instrument::LfoRateBase> listed;
	instrument::PhraseLanes used;

	PhraseSheet sheet;
	PhraseRoll roll;
	PhraseKeys keys;
	std::vector<Lane> lanes;
	juce::Label name, lengthLabel, readout;
	NumberDrag length{"Phrase length"};
	std::optional<instrument::Phrase> pulled; // the phrase as it was, while its length is in the hand
	InstrumentName instrument;
	MenuPill kind{"Roll"};
	RollPicker rolls;
	Segments source;
	juce::ComboBox knobs, snap;
	IconButton select, lock, loop, ghosts, fit, whole;
	juce::TextButton close_{"Close"};
	juce::ScrollBar scroll{false};

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PhraseEditor)
};
