// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "IconButton.h"
#include "KeyboardDock.h"
#include "LogoPanel.hpp"
#include "MixerDock.h"
#include "NavRail.h"
#include "PresetBar.h"
#include "SequencerDock.h"
#include "TransportBar.h"
#include "TuningColumn.h"

// Everything the window shows under its dialogs: the bar at the top, the views, what is docked below, the tuning. Built again
// when the look of the project changes.
class Desk final : public juce::Component
{
public:
	Desk(UiContext &context, std::function<void()> fullScreen);

	void show(instrument::MainView view, int module);
	void touched(const juce::String &parameterId); // a hand is on this knob
	void undone(); // everything must be read again
	bool togglePlay() { return transport.togglePlay(); }
	PresetBar &presets() { return presetBar; }
	void refreshPlaces(); // the view, or what is docked, has changed
	void followSession(); // it may have moved us to another view
	bool setFullScreen(bool on); // true when it changed

	void paint(juce::Graphics &g) override;
	void resized() override;

	static constexpr int WIDTH = 1560, HEIGHT = 960;

private:
	void makePage();

	UiContext &ui;
	const bool host;
	TransportBar transport;
	LogoPanel logo{"GRM Monolith"};
	PresetBar presetBar;
	IconButton fullScreenButton;
	NavRail rail;
	TuningColumn tuning;
	SequencerDock sequencer;
	MixerDock mixer;
	KeyboardDock keyboard;
	std::unique_ptr<juce::Component> page;
	int shownView = -1;
};
