// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "DockedPanel.h"
#include "PatternSelector.h"
#include "ClipTools.h"
#include "PhraseEditor.h"
#include "StepSheet.h"
#include "TrackLane.h"
#include "TrackLine.h"

// The sequencer under a view: the pattern bank, one lane a module, and the phrase of a track over them when it is opened.
// In Focus, the track of its module alone, in detail.
class SequencerDock final : public DockedPanel, private FrameClock::Listener
{
public:
	explicit SequencerDock(UiContext &context);
	~SequencerDock() override;

	int leastHeight() const override;
	int usualHeight(int shared, int panels) const override; // whatever the number of modules
	std::atomic<int> &chosenHeight() const override;		// its lanes and a phrase have one each
	bool holdsPhrase() const { return phraseEditor.isOpen(); }
	bool takesAll() const { return holdsPhrase() && ui.view.phraseWhole.load(); }
	std::function<void()> onHeightChange; // the phrase editor asks for more room, or gives it back
	void patternChanged();
	void touched(const juce::String &parameterId); // a knob: its curve comes under the eyes
	TrackLane &lane(int module) { return *lanes[static_cast<size_t>(module)]; }

	void act(instrument::ClipAct act); // on the roll when it is open, or on the open track
	bool keyPressed(const juce::KeyPress &key) override;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	int preferredHeight(bool tight) const;
	bool inFocus() const { return ui.view.shown() == instrument::MainView::Focus; }
	int openTrack() const { return ui.view.module.load(); }
	int wantedTrack() const; // in detail, -1 for all of them
	void followFocus();

	UiContext &ui;
	instrument::SequencerData &data;
	PatternSelector patterns;
	IconButton whole, dice, eraser;
	IconButton heard; // the notes, as they are written
	juce::TextButton follow{"Follow"}; // in words: whoever is carried away must find it at once
	int detailed = -1; // the module of Focus
	int opened = -1;   // the module whose track is open
	bool rollReturns = false; // the last module of Focus had its roll open, this one plays its steps
	StepSheet steps;
	ClipTools clips;
	std::vector<std::unique_ptr<TrackLane>> lanes; // one is shown, that of the module that is worked on
	std::vector<std::unique_ptr<TrackLine>> lines; // of the others
	PhraseEditor phraseEditor;
};
