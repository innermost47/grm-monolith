// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../core/FeelReading.h"
#include "../models/FeelSeat.hpp"
#include "ParamKnob.h"
#include "ParamSwitch.h"
#include "PlayerButton.h"

// What Feel does to one module: whether it follows the others, how far it goes along, and in words why it moves or not.
class FeelModuleBlock final : public juce::Component, private FrameClock::Listener
{
public:
	FeelModuleBlock(UiContext &context, int module);
	~FeelModuleBlock() override;
	void sit(const FeelSeat &seat);
	const juce::StringArray &said() const { return words; }
	void paint(juce::Graphics &g) override;

private:
	static constexpr int KNOBS = 4;
	void frame(double) override;
	juce::StringArray state() const;

	UiContext &ui;
	const int module;
	const instrument::FeelReading feel;
	ParamSwitch follows;
	PlayerButton player;
	std::array<std::unique_ptr<ParamKnob>, KNOBS> knobs; // the least, the middle, the most, how loose
	FeelSeat seat;
	juce::String name;
	juce::StringArray words;
};
