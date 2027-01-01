// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <optional>
#include "core/tuning/SharedTuning.h"
#include "widgets/shell/UiContext.h"

// One note of the scale that every module takes: turning it gives them all the same place for it, in one step that undo takes back.
// While they differ, it says so and moves none of them.
class SharedNote final : public juce::Component
{
public:
	SharedNote(UiContext &context, int note, juce::Colour colour);
	~SharedNote() override;
	void refresh(double resting); // where the dial rests while they differ
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void hold(bool on);

	UiContext &ui;
	const instrument::SharedTuning tuning;
	const int note;
	const juce::String name;
	juce::Slider dial;
	bool agrees = true;
	std::vector<juce::RangedAudioParameter *> held; // in the hand
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SharedNote)
};
