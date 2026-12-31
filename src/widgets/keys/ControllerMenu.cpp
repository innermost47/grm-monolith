// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/ControllerMenu.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "style/MenuPlace.h"

ControllerMenu::ControllerMenu(UiContext &context, int m)
	: ui(context), module(m), pill(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "controllers")
{
	setName(pill.getName());
	pill.setTooltip("The controllers that play " + juce::String(instrument::MODULE_NAMES[m]) + ": one, several, or every one");
	pill.onClick = [this] { open(); };
	addAndMakeVisible(pill);
	refresh();
	ui.frames.add(this);
}

ControllerMenu::~ControllerMenu() { ui.frames.remove(this); }

void ControllerMenu::open()
{
	const juce::Component::SafePointer<ControllerMenu> safe(this);
	auto menu = choices();
	menu.showMenuAsync(ui::choiceOptions(pill, menu), [safe, listed = offered()](int result)
	{
		if (safe != nullptr && result >= EVERY)
			safe->toggle(result < FIRST ? juce::String() : listed[result - FIRST].id);
	});
}

juce::Array<instrument::MidiDevice> ControllerMenu::offered() const
{
	auto devices = instrument::ControllerInputs::plugged();
	for (const auto &one : ui.processor.midiRoutes().devicesOf(module))
		devices.addIfNotAlreadyThere(one);
	return devices;
}

juce::PopupMenu ControllerMenu::choices() const
{
	const auto &chosen = ui.processor.midiRoutes().devicesOf(module);
	const auto plugged = instrument::ControllerInputs::plugged();
	juce::PopupMenu menu;
	menu.addItem(EVERY, "Every controller", true, chosen.isEmpty());
	menu.addSeparator();
	int id = FIRST;
	for (const auto &one : offered())
		menu.addItem(id++, one.name + (plugged.contains(one) ? "" : " (not plugged in)"), true, chosen.contains(one));
	return menu;
}

void ControllerMenu::toggle(const juce::String &id)
{
	auto &routes = ui.processor.midiRoutes();
	juce::Array<instrument::MidiDevice> chosen;
	if (id.isNotEmpty())
	{
		chosen = routes.devicesOf(module);
		for (const auto &one : offered())
			if (one.id == id && chosen.removeAllInstancesOf(one) == 0)
			{
				chosen.add(one);
				if (auto *alone = ui.processor.standalone(); alone != nullptr) // one that plays a module has to be on
				{
					if (one == instrument::ComputerKeys::device())
						alone->computer.turn(true);
					else
						alone->devices.setMidiInputDeviceEnabled(id, true);
				}
			}
	}
	routes.choose(module, std::move(chosen));
	refresh();
}

void ControllerMenu::refresh()
{
	auto &routes = ui.processor.midiRoutes();
	version = routes.version();
	const auto &chosen = routes.devicesOf(module);
	pill.setChoice(chosen.isEmpty() ? juce::String("Every controller") : chosen.size() == 1 ? chosen[0].name : juce::String(chosen.size()) + " controllers");
}

void ControllerMenu::frame(double)
{
	if (version != ui.processor.midiRoutes().version())
		refresh();
}
