// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "LaneDrone.h"
#include "TrackGlance.h"
#include "TrackSwitches.h"

// A track of the sequencer that is not the open one, on one line: who plays, its switches, its whole sequence. A click opens it.
class TrackLine final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	TrackLine(UiContext &context, int module);
	~TrackLine() override;

	std::function<void()> onOpen;
	TrackGlance &getGlance() { return glance; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseUp(const juce::MouseEvent &e) override;
	void mouseEnter(const juce::MouseEvent &) override { repaint(); }
	void mouseExit(const juce::MouseEvent &) override { repaint(); }

private:
	void frame(double elapsedSeconds) override;
	void refresh();

	UiContext &ui;
	const int module;
	TrackSwitches switches;
	TrackGlance glance;
	LaneDrone ribbons; // the strings of a tanpura that plays by itself
	int shown = -1;	   // the version of the names
	bool itself = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackLine)
};
