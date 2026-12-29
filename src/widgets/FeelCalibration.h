// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "ParamKnob.h"
#include "../core/InputConstants.hpp"

// How Feel hears each audio input: from its level to an effort, for a light touch or a heavy one. The direct sound never changes.
class FeelCalibration final : public juce::Component, private FrameClock::Listener
{
public:
	explicit FeelCalibration(UiContext &context);
	~FeelCalibration() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void select(int strip);
	void nameTabs();
	void frame(double) override;
	UiContext &ui;
	std::array<juce::TextButton, instrument::input::COUNT> tabs;
	std::array<std::unique_ptr<ParamKnob>, 4> knobs;
	juce::RangedAudioParameter *source = nullptr;
	juce::Rectangle<int> graph;
	juce::String channel;
	float peak = 0.0f, tint = 0.0f; // tint: how bright the input sounds, from -1 to 1
	unsigned names = 0;
	std::array<float, 4> values{};
};
