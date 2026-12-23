// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "../models/GlanceMark.hpp"
#include "../models/LoopFace.hpp"
#include "../models/SequencerData.h"
#include "StepHand.h"
#include "UiContext.h"

// The whole sequence of a track in one small picture, its steps or its notes, with the bars and the playhead: to be read, not
// written in.
class TrackGlance final : public juce::Component, private FrameClock::Listener
{
public:
	TrackGlance(UiContext &context, int module);
	~TrackGlance() override;

	const std::vector<instrument::GlanceMark> &getMarks() const { return marks; }
	int getCells() const { return cells; }
	instrument::LoopFace face() const; // the whole of it is in sight
	void paint(juce::Graphics &g) override;

private:
	void frame(double elapsedSeconds) override;
	void read();
	void readSteps(std::vector<instrument::GlanceMark> &into) const;
	void readPhrase(std::vector<instrument::GlanceMark> &into) const;
	void settle(std::vector<instrument::GlanceMark> &read, const std::vector<int> &notes) const; // how high each note stands
	float playhead() const; // share of the loop, -1 for none
	juce::Rectangle<int> around(float share) const;
	void paintCells(juce::Graphics &g) const;
	void paintMark(juce::Graphics &g, const instrument::GlanceMark &mark, juce::Colour ink) const;

	UiContext &ui;
	const int module;
	const instrument::SequencerData &data;
	const StepHand hand;
	std::vector<instrument::GlanceMark> marks;
	double bars = 1.0, waited = 0.0;
	int cells = 0; // of its grid: its steps, or the beats of a phrase
	instrument::SequencerGrid grid{};
	float at = -1.0f; // the playhead drawn last
	bool heard = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackGlance)
};
