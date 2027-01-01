// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "core/rolls/PhraseBank.h"
#include "models/sequencer/SequencerData.h"
#include "widgets/shell/FoldButton.h"
#include "widgets/shell/IconButton.h"
#include "widgets/modules/InstrumentName.h"
#include "widgets/rolls/LaneDrone.h"
#include "widgets/sequencer/tracks/LaneLoop.h"
#include "widgets/rolls/LanePhrase.h"
#include "widgets/rolls/RollPicker.h"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/PatternTools.h"
#include "widgets/sequencer/steps/StepCurveLanes.h"
#include "widgets/sequencer/steps/StepPen.h"
#include "widgets/sequencer/steps/StepSheet.h"
#include "widgets/sequencer/tracks/TrackOff.h"
#include "widgets/sequencer/tracks/TrackSwitches.h"
#include "widgets/shell/UiContext.h"
#include "widgets/keys/Wheel.h"

// One module in the sequencer: its instrument, its buttons, then its steps, one round stroke each. A stroke stands where the body is struck,
// is as wide as it is strong and as full as it is hard; the letter under it makes it slide into the next one. A track that plays a phrase has it in place of the steps.
// In detail, the curves of the steps stand under them. A tanpura may play by itself: its strings are there instead, beside its patterns,
// each of which may have another instrument.
class TrackLane final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	TrackLane(UiContext &context, int module, StepSheet &shared);
	~TrackLane() override;

	instrument::ControlView control(int target) const; // what a knob means on this track (StepCurves)
	LaneLoop &getLoop() { return loop; }
	void setDetailed(bool wanted);
	void act(instrument::ClipAct act); // on the steps, or on the phrase that has their place
	void actOn(instrument::ClipAct act, bool all);
	bool canPaste() const;
	bool isChosen() const { return curves == nullptr && ui.view.track.load() == module; } // among the four: the clipboard acts on it
	bool choosesBy(const juce::Component &pressed) const; // all of it but the keys that start, silence or fold a track, and its patterns
	void setFraming(bool on) { written.setFraming(on); }
	StepCurveLanes *getCurves() const { return curves.get(); } // in detail
	std::function<void()> onFold;
	std::function<void(int target)> onPhrase; // the roll of this track is asked for, with this curve or NOTE_LANE

	juce::Point<float> strokeAt(int step) const; // the centre of a step's stroke
	juce::Rectangle<float> noteBounds(int step) const;
	juce::Rectangle<float> slideBounds(int step) const; // the letter under a stroke
	juce::Rectangle<float> field(int step) const;		 // where its stroke moves

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDrag(const juce::MouseEvent &e) override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel) override;

private:
	void frame(double elapsedSeconds) override;
	bool playsPhrase() const;
	void suit(instrument::ClipAct wanted);
	int first() const { return loop.first(); } // of the steps shown, and the one after them
	int last() const { return loop.end(); }
	int playhead() const; // the step that sounds, -1 for none
	int curvesHeight() const;
	bool showsCards() const;
	bool isBlank() const { return showsCards() || TrackOff::isDue(ui, module); } // no steps to see, nor to touch
	juce::Rectangle<int> blankArea() const;
	bool isWide() const; // alone in the sequencer, what has the place of the steps has all its width
	void placeChoice(); // one row over it
	int laneHeight() const { return getHeight() - curvesHeight(); }
	juce::Rectangle<float> stepsArea() const;
	juce::Rectangle<float> column(int step) const;
	float radiusOf(float velocity) const;
	bool isLit(int step) const { return data.steps(module)[static_cast<size_t>(step)].gate.load(); }
	int stepAt(float x) const;
	juce::String nameOf(const instrument::StepState &step) const; // of its note, or of the stroke of a drum
	void paintStep(juce::Graphics &g, int step, bool sounding, bool heard) const;
	void paintAdded(juce::Graphics &g) const; // by Feel
	void refreshButtons();
	void openStep(int step);
	void removeNote(int index);
	void write(int step, const juce::MouseEvent &e); // the note comes, the stroke under the hand
	void holdStep(int step, const juce::MouseEvent &e);
	void frameTo(float x); // selects from the step where the drag started
	void paintSelection(juce::Graphics &g) const;
	void clear();
	void showStepMenu(int step);
	void showTrackMenu();
	void transpose(int semitones);
	template <class Change> void edit(Change change);

	UiContext &ui;
	const int module;
	const juce::Colour colour;
	instrument::SequencerData &data;
	StepSheet &steps;
	ModuleControlWatcher watcher;
	const StepHand hand;
	const instrument::DrumKit &kit; // of the hand
	StepPen pen;
	FoldButton fold;
	InstrumentName instrument;
	LanePhrase written;
	std::unique_ptr<StepCurveLanes> curves;
	LaneLoop loop; // its length, and which of its steps are shown
	TrackSwitches switches;
	PatternKeys patterns;
	PatternTools tools; // of the one that is shown
	IconButton more;
	ParamIcon drone; // of a tanpura: whether it plays by itself
	LaneDrone ribbons;
	RollPicker cards; // of the rolls it can take, until it has one
	TrackOff asleep; // while its module is
	juce::Rectangle<int> title; // after what the module is called, what its track is doing where there is room
	bool tellsState = false;
	int held = -1; // the step under the button of the mouse
	int framed = -1; // the one a selection starts from
	int turned = -1; // the one under the wheel
	Wheel turns;
	bool moved = false, placed = false; // placed: by the last press
	float heldStrike = 0.0f, heldVelocity = 0.0f;
	int drawnStep = -1;
	instrument::PatternId drawnPattern;
	unsigned drawnState = 0;
	unsigned drawnRevision = 0, drawnTurn = 0;
	float drawnPosition = -1.0f;
	unsigned long long drawnKit = 0;
	instrument::PhraseBank::Shared drawnPhrase;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackLane)
};
