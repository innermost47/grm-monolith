// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include "widgets/bodies/BodyView.h"
#include "widgets/bodies/BreathPanel.h"
#include "widgets/gestures/GestureTabs.h"
#include "widgets/shell/IconButton.h"
#include "widgets/dice/AssemblyDice.h"
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/bodies/MaterialMenu.h"
#include "widgets/bodies/ListensPanel.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/modules/ModuleSoundButton.h"
#include "widgets/modules/PlayerButton.h"
#include "widgets/knobs/Segments.h"
#include "widgets/pages/ModulePages.h"

// A module on its own, in Focus: its body large, its settings page by page, its gestures, its breath and what it listens to.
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
	void refreshPages();
	void showPage(instrument::FocusTopic topic);

	UiContext &ui;
	const int module;
	const juce::String prefix;
	ModuleControlWatcher watcher;
	ModulePowerSwitch power;
	BodyView body;
	ParamMenu geom;
	MaterialMenu material;
	ParamMenu exciter;
	InstrumentMenu stand, table, bridge; // what the strings stand on
	std::unique_ptr<ParamMenu> instrument;
	ModuleSoundButton sounds;
	AssemblyDice dice;
	PlayerButton player;
	IconButton played; // by a click on its drawing
	std::vector<instrument::FocusTopic> topics;
	juce::StringArray topicNames;
	std::unique_ptr<Segments> tabs;
	std::unique_ptr<ModulePage> page;
	instrument::FocusTopic shown = instrument::FocusTopic::Count;
	int exciterShown = -1;
	Segments sides;
	GestureTabs gestures;
	BreathPanel breath;
	ListensPanel listens;
	juce::Rectangle<int> picture, sheet, side;
};
