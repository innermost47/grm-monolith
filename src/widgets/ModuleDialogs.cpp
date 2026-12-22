// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModuleDialogs.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/player/BreathConstants.hpp"
#include "../models/ExciterType.hpp"
#include "../models/ModuleGeom.hpp"
#include "DrumEditor.h"
#include "FluteMenu.h"
#include "JingleMenu.h"
#include "KeyTimingControl.h"
#include "KeyboardOptions.h"
#include "MeendControl.h"
#include "PluckDialog.hpp"
#include "RoomKeyRow.h"
#include "ShakeDialog.hpp"
#include "SitarEditor.h"
#include "StringCourseMenu.h"
#include "VoiceDialog.hpp"

namespace
{
	juce::String prefixOf(int module) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)); }
}

bool ModuleDialogs::hasSource(int exciter)
{
	return exciter == instrument::ExciterPluck || exciter == instrument::ExciterShake || exciter == instrument::ExciterVoice;
}

juce::String ModuleDialogs::sourceName(int exciter)
{
	return exciter == instrument::ExciterPluck ? "Pluck" : exciter == instrument::ExciterShake ? "Shake" : "Voice";
}

void ModuleDialogs::showSource(UiContext &ui, int module)
{
	const juce::String prefix = prefixOf(module), title = juce::String(instrument::MODULE_NAMES[module]);
	const int exciter = juce::roundToInt(ui.state.getRawParameterValue(prefix + "exciter")->load());
	if (exciter == instrument::ExciterPluck)
		ui.present(std::make_unique<PluckDialog>(ui.state, prefix, title));
	else if (exciter == instrument::ExciterShake)
		ui.present(std::make_unique<ShakeDialog>(ui.state, prefix, title));
	else if (exciter == instrument::ExciterVoice)
		ui.present(std::make_unique<VoiceDialog>(ui.state, prefix, title));
}

void ModuleDialogs::showRoomKeys(UiContext &ui)
{
	auto shown = std::make_unique<Modal>("Room / Key Distance");
	shown->setMessage("Each module comes near for its own keys. The phase moves its zone along the keyboard.");
	for (int i = 0; i < instrument::NUM_MODULES; ++i)
		shown->addControl(std::make_unique<RoomKeyRow>(ui.state, prefixOf(i), instrument::MODULE_NAMES[i], ui::moduleColour(i)));
	shown->addButton("Done");
	ui.present(std::move(shown));
}

void ModuleDialogs::showBody(UiContext &ui, int module)
{
	const juce::String prefix = prefixOf(module), title = juce::String(instrument::MODULE_NAMES[module]);
	auto &state = ui.state;
	if (state.getRawParameterValue(prefix + "geom")->load() == instrument::GEOM_MEMBRANE)
	{
		auto drum = std::make_unique<Modal>(title + " / Drum");
		const ui::Dimensions sizes;
		drum->setContent(std::make_unique<DrumEditor>(state, prefix, [&ui, module] { return ui.processor.takeStrokes(module); }), sizes.drumWidth, sizes.drumHeight);
		drum->addButton("Done");
		ui.present(std::move(drum));
		return;
	}
	const bool strings = state.getRawParameterValue(prefix + "geom")->load() == instrument::GEOM_STRING;
	auto shown = std::make_unique<Modal>(title + (strings ? " / Strings" : " / Keyboard"));
	if (!strings)
	{
		shown->setMessage("Mono plays the last held key. Legato connects overlapping keys. Per-string modes require a string set and otherwise play polyphonically.");
		const int geom = juce::roundToInt(state.getRawParameterValue(prefix + "geom")->load());
		if (geom == instrument::GEOM_BELL)
			shown->addControl(std::make_unique<JingleMenu>(state, prefix));
		// A tube the lips blow is a didgeridoo or a horn, not a flute.
		const bool lips = state.getRawParameterValue(prefix + "exciter")->load() == instrument::ExciterLips;
		if (!lips && (geom == instrument::GEOM_OPEN_TUBE || geom == instrument::GEOM_CLOSED_TUBE))
			shown->addControl(std::make_unique<FluteMenu>(state, prefix));
		shown->addParameterMenu(state, prefix + "voicing");
		const int exciter = juce::roundToInt(state.getRawParameterValue(prefix + "exciter")->load());
		if (exciter == instrument::ExciterLips || exciter == instrument::ExciterReed || exciter == instrument::ExciterBlow)
			shown->addParameterMenu(state, prefix + instrument::breath::PARAMETER)
				.setTooltip("Whether the player's lungs empty while a note lasts. Circular: the cheeks blow while they breathe in through the nose, in time, the more often the harder they blow. An organ pipe has bellows.");
		shown->addControl(std::make_unique<KeyboardOptions>(state, prefix));
		shown->addControl(std::make_unique<KeyTimingControl>(state, prefix));
		shown->addButton("Done");
		ui.present(std::move(shown));
		return;
	}
	const bool strike = state.getRawParameterValue(prefix + "exciter")->load() == instrument::ExciterStrike;
	shown->setMessage(strike ? "Strings count from the bass. Piano above zero takes over the strings and bridge. Lid and solo apply only to Piano."
		: "Strings count from the bass. For sitar, overlap keys in per-string legato to pull a stopped string within its reach.");
	shown->addParameterMenu(state, prefix + "string_set");
	shown->addControl(std::make_unique<StringCourseMenu>(state, prefix));
	shown->addParameterMenu(state, prefix + "string_bridge");
	shown->addParameterMenu(state, prefix + instrument::bridge::THREAD_ID);
	shown->addParameterMenu(state, prefix + "voicing");
	shown->addControl(std::make_unique<KeyboardOptions>(state, prefix));
	shown->addControl(std::make_unique<KeyTimingControl>(state, prefix));
	shown->addControl(std::make_unique<MeendControl>(state, prefix));
	auto &drone = shown->addParameterSwitch(state, prefix + instrument::AUTO_TANPURA_ID, "Auto tanpura  /  Play with transport");
	shown->enableForChoice(drone, *state.getParameter(prefix + "string_set"), instrument::Tanpura);
	if (strike)
	{
		shown->addParameterSwitch(state, prefix + "lid_closed", "Close piano lid");
		shown->addParameterSwitch(state, prefix + "player_side", "Listen from the player side");
		shown->addParameterSwitch(state, prefix + "board_solo", "Solo soundboard (below 2.5 kHz)");
	}
	shown->addButton("Done");
	auto showStrings = [&ui, prefix, title](bool rhythm)
	{
		auto panel = std::make_unique<Modal>(title + " / Open strings");
		const ui::Dimensions sizes;
		panel->setContent(std::make_unique<SitarEditor>(ui.state, prefix, rhythm),
			sizes.tarabWidth + sizes.modalSide, sizes.tarabHeight + sizes.sitarTabs + 2 * sizes.modalRow);
		panel->addButton("Done");
		ui.present(std::move(panel));
	};
	auto &chikariButton = shown->addButton("Chikari...", [showStrings] { showStrings(true); });
	shown->enableForChoices(chikariButton, *state.getParameter(prefix + "string_set"), {instrument::Sitar, instrument::Sarod});
	shown->addButton("Tarab...", [showStrings] { showStrings(false); });
	ui.present(std::move(shown));
}
