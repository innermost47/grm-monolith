// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/FoldButton.h"
#include "widgets/rolls/LaneDrone.h"
#include "widgets/rolls/RollOffer.h"
#include "widgets/sequencer/LoopDial.h"
#include "widgets/sequencer/PatternKeys.h"
#include "widgets/sequencer/tracks/TrackGlance.h"
#include "widgets/sequencer/tracks/TrackSwitches.h"

// A track of the sequencer that is folded, on one line: who plays, its switches, its patterns, the whole sequence of the one it plays, where steps can
// be written. Its left opens it, a click elsewhere chooses it.
class TrackLine final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	TrackLine(UiContext &context, int module, StepSheet &shared);
	~TrackLine() override;

	std::function<void()> onOpen, onChoose, onPhrase;
	TrackGlance &getGlance() { return glance; }
	LoopDial &getDial() { return dial; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;

private:
	void frame(double elapsedSeconds) override;
	void refresh();

	UiContext &ui;
	const int module;
	FoldButton fold;
	TrackSwitches switches;
	PatternKeys patterns;
	TrackGlance glance;
	LoopDial dial;	   // where it is in its loop, under that of the open track
	RollOffer rolls;   // until it has one, before its sequence
	LaneDrone ribbons; // the strings of a tanpura that plays by itself
	int shown = -1;	   // the version of the names
	bool itself = false, chosen = false, offers = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackLine)
};
