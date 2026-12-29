// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "FeelCalibration.h"
#include "FeelScope.h"
#include "ParamKnob.h"
#include "ParamSwitch.h"

// Feel in one view: who follows, the energy they share, how they answer it, and how each input is heard.
class FeelPage final : public juce::Component, private FrameClock::Listener
{
public:
	explicit FeelPage(UiContext &context);
	~FeelPage() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double) override;
	UiContext &ui;
	std::array<std::unique_ptr<ParamSwitch>, instrument::NUM_MODULES> followers; // the modules that follow the others
	FeelScope scope;
	FeelCalibration inputs;
	std::array<std::unique_ptr<ParamKnob>, 3> manner;
	std::array<std::unique_ptr<ParamSwitch>, 2> habits;
	juce::Rectangle<int> ensemble, answers;
	juce::String status;
};
