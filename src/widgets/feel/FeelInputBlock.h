// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/feel/FeelSeat.hpp"
#include "widgets/feel/InputHearing.h"
#include "widgets/knobs/ParamKnob.h"

// How Feel hears one audio input: from its level to an effort, for a light touch or a heavy one. The direct sound never changes.
class FeelInputBlock final : public juce::Component, private FrameClock::Listener
{
public:
	FeelInputBlock(UiContext &context, int strip);
	~FeelInputBlock() override;
	void sit(const FeelSeat &seat);
	const juce::String &said() const { return words; }
	const juce::String &called() const { return name; }
	void paint(juce::Graphics &g) override;

private:
	void frame(double) override;

	UiContext &ui;
	const int strip;
	const InputHearing ear;
	std::array<std::unique_ptr<ParamKnob>, FeelSeat::OF_AN_INPUT> knobs;
	FeelSeat seat;
	juce::String name, words;
};
