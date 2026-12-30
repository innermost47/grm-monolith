// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/feel/FeelInputBlock.h"
#include "widgets/feel/FeelModuleBlock.h"
#include "widgets/feel/FeelPlan.h"

// Every setting of Feel on its cards of cloth: each module, each input, and how the ensemble answers.
class FeelBoard final : public juce::Component
{
public:
	explicit FeelBoard(UiContext &context);
	void lay(const FeelPlan &plan);
	void paint(juce::Graphics &g) override;

private:
	std::array<std::unique_ptr<FeelModuleBlock>, instrument::NUM_MODULES> modules;
	std::array<std::unique_ptr<FeelInputBlock>, instrument::input::COUNT> inputs;
	std::array<std::unique_ptr<ParamKnob>, 2> manner;
	std::array<std::unique_ptr<ParamSwitch>, 2> habits;
	std::vector<juce::Path> cards;
	juce::Image cloth; // the cards, drawn once
	float scale = 0.0f, matter = 0.0f;
	juce::Colour dyed;
};
