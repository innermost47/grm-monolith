// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "BodyView.h"
#include "BreathPanel.h"
#include "GestureTabs.h"
#include "IconButton.h"
#include "KnobSheet.h"
#include "ModuleSoundButton.h"
#include "ListensPanel.h"
#include "ModulePowerSwitch.h"
#include "MusicianView.h"
#include "Segments.h"

// A module on its own, in Focus: its body large, all its knobs, its gestures, its breath and what it listens to.
class ModuleFace final : public juce::Component
{
public:
	ModuleFace(UiContext &context, int module);

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;

private:
	void refresh();
	void showSide(int side);
	void showFigure();

	UiContext &ui;
	const int module;
	const juce::String prefix;
	ModuleControlWatcher watcher;
	ModulePowerSwitch power;
	IconButton settings;
	juce::TextButton source;
	BodyView body;
	MusicianView player;
	Segments figure;
	ParamMenu geom, material, exciter;
	std::unique_ptr<ParamMenu> instrument;
	ModuleSoundButton sounds;
	KnobSheet knobs;
	juce::Viewport scroller; // of the knobs, when what is docked below leaves too little room
	Segments sides;
	GestureTabs gestures;
	BreathPanel breath;
	ListensPanel listens;
	juce::Rectangle<int> picture, sheet, side;
};
