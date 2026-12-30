// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/feel/FeelReading.h"
#include "core/modules/PlayerLinks.h"
#include "models/feel/FeelSeat.hpp"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamSwitch.h"
#include "widgets/knobs/ParamWatch.h"
#include "widgets/modules/PlayerButton.h"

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
	void frame(double) override;
	juce::StringArray state() const;
	bool canAnswer() const; // a percussion, that lets some of the rhythm of the others in
	juce::String nameOf(int source) const; // whose figure it plays with

	UiContext &ui;
	const int module;
	const instrument::FeelReading feel;
	const instrument::PlayerLinks links;
	ParamWatch watch; // of what canAnswer() depends on
	bool answering = false;
	ParamSwitch follows;
	PlayerButton player;
	static constexpr std::size_t HEED = 5, ANSWERS = 6, INFLUENCE = FeelSeat::KNOBS; // the first and the last in one place: the one of whoever follows, the one of whoever leads
	std::array<std::unique_ptr<ParamKnob>, INFLUENCE + 1> knobs; // the least, the middle, the most, how loose, how much of the rhythm of the others, and these three
	FeelSeat seat;
	juce::String name;
	juce::StringArray words;
};
