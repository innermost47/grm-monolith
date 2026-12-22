// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../models/MusicianPose.hpp"
#include "UiContext.h"

// The player of a module: what they hold is what the module is, their chest is the air the engine counts, their hands move with
// what sounds.
class MusicianView final : public juce::Component, public juce::SettableTooltipClient, private FrameClock::Listener
{
public:
	MusicianView(UiContext &context, int module);
	~MusicianView() override;
	void paint(juce::Graphics &g) override;
	void mouseUp(const juce::MouseEvent &e) override;
	std::function<void()> onClick;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	const int module;
	ui::MusicianPose pose;
	double waited = 0.0;
};
