// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include "../core/PhraseBank.h"
#include "../models/SequencerData.h"
#include "IconButton.h"
#include "InstrumentName.h"
#include "ModuleControlWatcher.h"
#include "UiContext.h"
#include "Wheel.h"

// One module in the sequencer: its instrument, its buttons, then its steps, one round stroke each. A stroke stands where the body is struck,
// is as wide as it is strong and as full as it is hard; the letter under it makes it slide into the next one. A track that plays a phrase shows it in place of the steps.
class TrackLane final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	TrackLane(UiContext &context, int module);
	~TrackLane() override;

	instrument::ControlView control(int target) const; // what a knob means on this track (StepCurves)
	void showSteps(int first, int last);
	std::function<void()> onPhrase; // the phrase of this track is asked for
	std::function<int()> laneShown; // which curve its picture shows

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
	double phrasePosition() const;
	int playhead() const; // the step that sounds, -1 for none
	juce::Rectangle<float> stepsArea() const;
	juce::Rectangle<float> column(int step) const;
	float radiusOf(const instrument::StepState &step) const;
	bool isLit(int step) const { return data.steps(module)[static_cast<size_t>(step)].gate.load(); }
	int stepAt(float x) const;
	float strikeOf(const instrument::StepState &step) const;
	void paintStep(juce::Graphics &g, int step, bool sounding, bool heard) const;
	void refreshButtons();
	void openStep(int step);
	void strikeAt(instrument::StepState &step, int index, float y) const;
	void showStepMenu(int step);
	void showTrackMenu();
	void transpose(int semitones);
	template <class Change> void edit(Change change);

	UiContext &ui;
	const int module;
	const juce::Colour colour;
	instrument::SequencerData &data;
	ModuleControlWatcher watcher;
	const std::atomic<float> *position;
	InstrumentName instrument;
	IconButton launch, solo, mute, phrase, more;
	juce::Rectangle<int> title; // what the module is called, and what its track is doing where there is room
	bool tellsState = false;
	int first = 0, last = instrument::SEQ_STEPS;
	int held = -1; // the step under the button of the mouse
	int turned = -1; // the one under the wheel
	Wheel turns;
	bool moved = false, placed = false; // placed: by the last press
	float heldStrike = 0.0f, heldVelocity = 0.0f;
	int drawnStep = -1, drawnPattern = -1;
	unsigned drawnState = 0;
	float drawnPosition = -1.0f;
	double drawnPhraseAt = -1.0;
	instrument::PhraseBank::Shared drawnPhrase;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackLane)
};
