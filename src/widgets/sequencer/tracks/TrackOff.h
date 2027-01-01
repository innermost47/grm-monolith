// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/shell/UiContext.h"

// What a track shows while its module is off and nothing is written there: that it is off, and the switch that wakes it.
class TrackOff final : public juce::Component
{
public:
	TrackOff(UiContext &context, int module);
	static bool isDue(const UiContext &ui, int track);
	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;

private:
	juce::Rectangle<int> line() const; // the words and the switch, in the middle
	int wordsWidth() const;
	UiContext &ui;
	const int module;
	const juce::String words;
	ModulePowerSwitch power;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(TrackOff)
};
