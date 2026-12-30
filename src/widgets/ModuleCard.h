// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "BodyView.h"
#include "BreathColumn.h"
#include "GestureTabs.h"
#include "IconButton.h"
#include "InstrumentName.h"
#include "ModuleControlWatcher.h"
#include "ModulePowerSwitch.h"
#include "AssemblyDice.h"
#include "InstrumentMenu.h"
#include "MaterialMenu.h"
#include "ModuleSoundButton.h"
#include "ControlCell.h"
#include "ParamIcon.h"
#include "ParamMenu.h"
#include "PlayerButton.h"
#include "TarabBadge.h"
#include "VoicingColumn.h"

// A module at a glance, in Overview: its body, what it is made of, the knobs that are heard, and its gestures.
class ModuleCard final : public juce::Component
{
public:
	ModuleCard(UiContext &context, int module);

	ModulePowerSwitch &getPower() { return power; }
	std::function<void()> onFold; // into a column: the others take its room
	void setFoldable(bool canFold) { fold.setVisible(canFold); }

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;

private:
	void refresh();
	void layRoutes();
	void layModes();

	UiContext &ui;
	const int module;
	const juce::String prefix;
	ModuleControlWatcher watcher;
	ModulePowerSwitch power;
	IconButton settings, fold;
	ModuleSoundButton sounds;
	AssemblyDice dice;
	juce::TextButton focus, source;
	InstrumentName name;
	TarabBadge tarab;
	BodyView body;
	ParamIcon keys, steps, pitch, feel; // what plays it, whether its body follows the notes, and its part the others
	PlayerButton player;
	VoicingColumn voicing; // how it is played, under its switch
	BreathColumn breath;
	ParamMenu geom;
	MaterialMenu material;
	ParamMenu exciter;
	std::unique_ptr<ParamMenu> instrument;
	std::string instrumentId;
	std::vector<std::string> suffixes; // of the knobs
	std::vector<std::unique_ptr<ParamControl>> knobs;
	GestureTabs gestures;
};
