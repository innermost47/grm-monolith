// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/window/GlanceMark.hpp"
#include "models/sequencer/LoopFace.hpp"
#include "models/sequencer/SequencerData.h"
#include "widgets/sequencer/steps/StepHand.h"
#include "widgets/sequencer/steps/StepPen.h"
#include "widgets/sequencer/steps/StepSheet.h"
#include "widgets/shell/UiContext.h"

// The whole sequence of a track in one small picture, its steps or its notes, with the bars and the playhead. A click writes a step
// there, a double-click removes one; what else a step has is set on the open track.
class TrackGlance final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	TrackGlance(UiContext &context, int module, const StepSheet &shared);
	~TrackGlance() override;

	const std::vector<instrument::GlanceMark> &getMarks() const { return marks; }
	int getCells() const { return cells; }
	instrument::LoopFace face() const; // the whole of it is in sight
	juce::Rectangle<float> cell(int step, int steps = 1) const;
	std::function<void()> onChoose; // a hand is on it
	std::function<void(int step)> onWrite;

	void paint(juce::Graphics &g) override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &) override { hover(-1); }

private:
	void frame(double elapsedSeconds) override;
	void read();
	bool playsSteps() const { return !data.phrases.enabled(data.shown(module)); }
	int stepAt(float x) const; // -1 where none can be written
	void hover(int step);
	void write(int step);
	void readSteps(std::vector<instrument::GlanceMark> &into) const;
	void readPhrase(std::vector<instrument::GlanceMark> &into) const;
	void readAdded(std::vector<instrument::GlanceMark> &into) const; // by Feel
	void settle(std::vector<instrument::GlanceMark> &read, const std::vector<int> &notes, const std::vector<int> &written) const; // how high each note stands among those
	std::vector<int> writtenNotes() const;
	float playhead() const; // share of the loop, -1 for none
	juce::Rectangle<int> around(float share) const;
	void paintCells(juce::Graphics &g) const;
	void paintAdded(juce::Graphics &g) const;
	void paintMark(juce::Graphics &g, const instrument::GlanceMark &mark, juce::Colour ink) const;

	UiContext &ui;
	const int module;
	instrument::SequencerData &data;
	const StepHand hand;
	StepPen pen;
	const StepSheet &sheet;
	std::vector<instrument::GlanceMark> marks, added;
	instrument::PatternId drawnPattern;
	unsigned drawnRevision = 0;
	double bars = 1.0, waited = 0.0;
	int cells = 0; // of its grid: its steps, or the beats of a phrase
	instrument::SequencerGrid grid{};
	float at = -1.0f; // the playhead drawn last
	bool heard = false;
	int hovered = -1, pressed = -1; // steps
	bool placed = false;			// by the last press
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackGlance)
};
