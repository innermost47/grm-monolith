// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/ParamMenu.h"

// Who blows into the module, how they breathe, and the air left in their lungs.
class BreathPanel final : public juce::Component, private FrameClock::Listener
{
public:
	BreathPanel(UiContext &context, ModuleControlWatcher &watcher, int module);
	~BreathPanel() override;
	void refresh();
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	void frame(double elapsedSeconds) override;
	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	const juce::String prefix;
	ParamMenu breathing;
	float air = -1.0f;
	bool inhaling = false, blowing = false, blows = false;
};
