// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/modules/ModuleTabs.h"
#include "widgets/shell/DockedPanel.h"
#include "widgets/sequencer/SceneSelector.h"
#include "widgets/sequencer/ClipTools.h"
#include "widgets/rolls/phrase/PhraseEditor.h"
#include "widgets/sequencer/steps/StepSheet.h"
#include "widgets/sequencer/tracks/TrackStack.h"

// The sequencer under a view: the scene bank, the tracks, open or folded, and the phrase of one over them when it is opened.
// Every track, or one of them alone: its roll, or its steps in detail. Whatever the view above shows.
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
	bool showsOne() const { return phraseEditor.isOpen() || ui.view.oneTrack.load(); }
	void showOne(bool one);
	void pairWithModule(); // elsewhere than in Focus, one choice for both
	bool hasRoll(int track) const;
	void followTrack();
	void refreshFolds();

	UiContext &ui;
	instrument::SequencerData &data;
	SceneSelector scenes;
	IconButton unfoldAll, foldAll; // over the arrows of the tracks
	ModuleTabs tabs; // which track, when there is one
	IconButton dice, alone, eraser;
	IconButton heard; // the notes, as they are written
	juce::TextButton follow{"Follow"}; // in words: whoever is carried away must find it at once
	int detailed = -1; // the track that is alone
	int lastModule = -1;
	unsigned restored = 0;
	bool following = false; // the roll goes with the track, nobody closed it
	bool rollReturns = false; // the last module had its roll open, this one plays its steps
	StepSheet steps;
	ClipTools clips;
	TrackStack tracks;
	PhraseEditor phraseEditor;
};
