// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/bodies/BodyView.h"
#include "widgets/bodies/BreathColumn.h"
#include "widgets/gestures/GestureTabs.h"
#include "widgets/shell/IconButton.h"
#include "widgets/modules/InstrumentName.h"
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/modules/ModulePowerSwitch.h"
#include "widgets/dice/AssemblyDice.h"
#include "widgets/modules/InstrumentMenu.h"
#include "widgets/bodies/MaterialMenu.h"
#include "widgets/modules/ModuleSoundButton.h"
#include "widgets/knobs/ControlCell.h"
#include "widgets/knobs/ParamIcon.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/modules/PlayerButton.h"
#include "widgets/bodies/TarabBadge.h"
#include "widgets/keys/KeysColumn.h"
#include "widgets/keys/VoicingColumn.h"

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
	KeysColumn meaning; // what its keys are
	ParamMenu geom;
	MaterialMenu material;
	ParamMenu exciter;
	std::unique_ptr<ParamMenu> instrument;
	std::string instrumentId;
	std::vector<std::string> suffixes; // of the knobs
	std::vector<std::unique_ptr<ParamControl>> knobs;
	GestureTabs gestures;
};
