// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/DockedPanel.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/ClipTools.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/sequencer/steps/StepSheet.h"
#include "widgets/sequencer/tracks/TrackStack.h"

// The sequencer under a view: the scene bank, the tracks, open or folded, and the phrase of one over them when it is opened.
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
	void sceneChanged();
	void touched(const juce::String &parameterId); // a knob: its curve comes under the eyes
	TrackLane &lane(int module) { return tracks.lane(module); }

	void act(instrument::ClipAct act); // on the roll when it is open, or on the open track
	bool keyPressed(const juce::KeyPress &key) override;

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	int preferredHeight(bool tight) const;
	bool inFocus() const { return ui.view.shown() == instrument::MainView::Focus; }
	int wantedTrack() const; // in detail, -1 for all of them
	void followModule();
	void refreshFolds();

	UiContext &ui;
	instrument::SequencerData &data;
	SceneSelector scenes;
	IconButton unfoldAll, foldAll; // over the arrows of the tracks
	IconButton dice, whole, eraser;
	IconButton heard; // the notes, as they are written
	juce::TextButton follow{"Follow"}; // in words: whoever is carried away must find it at once
	int detailed = -1; // the module of Focus
	bool rollReturns = false; // the last module had its roll open, this one plays its steps
	StepSheet steps;
	ClipTools clips;
	TrackStack tracks;
	PhraseEditor phraseEditor;
};
