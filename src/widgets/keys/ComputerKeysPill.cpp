// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/ComputerKeysPill.h"
#include "PluginProcessor.h"
#include "core/tuning/Tuning.h"
#include "style/MenuPlace.h"

using instrument::KeyLayout;
using instrument::KeyPlaces;

ComputerKeysPill::ComputerKeysPill(UiContext &context, const juce::String &name) : ui(context), pill(name)
{
	setName(name);
	pill.setTooltip("Where the letters of the computer play, and how hard");
	pill.onClick = [this]
	{
		auto menu = choices();
		menu.showMenuAsync(ui::menuOptions(pill));
	};
	addAndMakeVisible(pill);
	refresh();
	ui.frames.add(this);
}

ComputerKeysPill::~ComputerKeysPill() { ui.frames.remove(this); }

juce::PopupMenu ComputerKeysPill::choices()
{
	auto &keys = ui.processor.standalone()->computer;
	juce::PopupMenu menu;
	const auto line = [&](const char *text, KeyPlaces::Place place, std::function<void()> act)
	{
		juce::PopupMenu::Item item(text);
		item.shortcutKeyDescription = juce::String::charToString(keys.letter(place)).toUpperCase();
		item.setEnabled(keys.isOn()).setAction(std::move(act));
		menu.addItem(std::move(item));
	};
	menu.addItem("The letters play", true, keys.isOn(), [&keys] { keys.turn(!keys.isOn()); });
	menu.addSeparator();
	line("An octave lower", KeyPlaces::LowerOctave, [&keys] { keys.shift(-1); });
	line("An octave higher", KeyPlaces::HigherOctave, [&keys] { keys.shift(1); });
	line("Softer", KeyPlaces::Softer, [&keys] { keys.harden(-1); });
	line("Harder", KeyPlaces::Louder, [&keys] { keys.harden(1); });
	menu.addSeparator();
	juce::PopupMenu layouts;
	for (int i = 0; i < static_cast<int>(KeyLayout::Count); ++i)
		layouts.addItem(KeyPlaces::LAYOUT_NAMES[i], true, static_cast<int>(keys.layout()) == i, [&keys, i] { keys.setLayout(static_cast<KeyLayout>(i)); });
	menu.addSubMenu("Printed on the keys", layouts);
	return menu;
}

void ComputerKeysPill::refresh()
{
	const auto &keys = ui.processor.standalone()->computer;
	version = keys.version();
	owner = ui.letters.taken();
	const auto note = [](int key) { return juce::String(instrument::Tuning::noteName(key)); };
	pill.setChoice(!keys.isOn() ? juce::String("Letters off") : owner != nullptr ? juce::String(owner) + " has the letters"
		: note(keys.lowest()) + " to " + note(keys.lowest() + KeyPlaces::NOTES - 1) + ", " + juce::String(juce::roundToInt(100.0 * keys.strength() / 127.0)) + " %");
}

void ComputerKeysPill::frame(double)
{
	if (version != ui.processor.standalone()->computer.version() || owner != ui.letters.taken())
		refresh();
}
