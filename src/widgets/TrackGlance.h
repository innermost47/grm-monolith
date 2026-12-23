// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "../models/LoopFace.hpp"
#include "../models/SequencerData.h"
#include "DrumKit.h"
#include "UiContext.h"

// The whole sequence of a track in one small picture, its steps or its notes, with the bars and the playhead: to be read, not
// written in.
class TrackGlance final : public juce::Component, private FrameClock::Listener
{
public:
	TrackGlance(UiContext &context, int module);
	~TrackGlance() override;

	struct Mark
	{
		float from = 0.0f, to = 0.0f; // shares of the loop
		float height = 0.0f;		  // 0 the lowest of its notes, 1 the highest
		float strength = 0.0f;
		bool stroke = false; // of a drum: it has no length
		bool operator==(const Mark &o) const { return from == o.from && to == o.to && height == o.height && strength == o.strength && stroke == o.stroke; }
	};
	const std::vector<Mark> &getMarks() const { return marks; }
	int getCells() const { return cells; }
	instrument::LoopFace face() const; // the whole of it is in sight
	void paint(juce::Graphics &g) override;

private:
	void frame(double elapsedSeconds) override;
	void read();
	void readSteps(std::vector<Mark> &into) const;
	void readPhrase(std::vector<Mark> &into) const;
	void settle(std::vector<Mark> &read, const std::vector<int> &notes) const; // how high each stands
	float playhead() const; // share of the loop, -1 for none
	juce::Rectangle<int> around(float share) const;
	void paintCells(juce::Graphics &g) const;

	UiContext &ui;
	const int module;
	const instrument::SequencerData &data;
	const DrumKit kit;
	std::vector<Mark> marks;
	double bars = 1.0, waited = 0.0;
	int cells = 0; // of its grid: its steps, or the beats of a phrase
	instrument::SequencerGrid grid{};
	float at = -1.0f; // the playhead drawn last
	bool heard = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackGlance)
};
