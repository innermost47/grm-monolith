// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PlayerButton.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../style/MenuPlace.h"

PlayerButton::PlayerButton(UiContext &context, int m) : ui(context), module(m), links(context.state), watch(context.state), button(ui::IconId::player, {})
{
	const juce::String id = juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::player::ID;
	setName(id);
	button.setName(id + "_button");
	button.setTitle("Who plays " + juce::String(instrument::MODULE_NAMES[module]));
	button.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
	button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	button.onClick = [this]
	{
		auto lines = menu();
		lines.showMenuAsync(ui::choiceOptions(*this, lines));
	};
	button.moreTip = [this]
	{
		const auto others = companions(ui, module);
		return others.isEmpty() ? juce::String("Its own musician plays it. Tied to other modules, one musician plays them all: one rhythm from the dice, one energy in Feel, two hands in all.")
								: "One musician plays it with " + others + ": one rhythm from the dice, one energy in Feel, two hands in all.";
	};
	addAndMakeVisible(button);
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
		watch.add(juce::String(instrument::ParameterRegistry::modulePrefix(other)) + instrument::player::ID);
	frame(0.0);
	ui.frames.add(this);
}

PlayerButton::~PlayerButton() { ui.frames.remove(this); }

void PlayerButton::frame(double)
{
	if (watch.moved())
		button.setToggleState(links.read().shares(module), juce::dontSendNotification);
}

juce::String PlayerButton::companions(UiContext &ui, int module)
{
	const auto players = instrument::PlayerLinks(ui.state).read();
	juce::StringArray names;
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
		if (players.together(module, other))
			names.add(ui.modules.nameOf(other));
	return names.joinIntoString(", ");
}

void PlayerButton::change(const std::function<void(instrument::Players &)> &tie)
{
	ui.processor.edits().changeSound([&]
	{
		auto players = links.read();
		tie(players);
		links.write(players);
	});
}

juce::PopupMenu PlayerButton::menu()
{
	const auto players = links.read();
	juce::PopupMenu lines;
	lines.addSectionHeader("One musician plays " + ui.modules.nameOf(module) + " and");
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
	{
		if (other == module)
			continue;
		const juce::String letter(instrument::MODULE_NAMES[other]), name = ui.modules.nameOf(other);
		const bool tied = players.together(module, other);
		lines.addItem(name == letter ? letter : letter + ": " + name, true, tied, [safe = juce::Component::SafePointer<PlayerButton>(this), other, tied]
		{
			if (safe != nullptr)
				safe->change([m = safe->module, other, tied](instrument::Players &all) { tied ? all.leave(other) : all.join(m, other); });
		});
	}
	lines.addSeparator();
	lines.addItem("Its own musician", players.shares(module), !players.shares(module), [safe = juce::Component::SafePointer<PlayerButton>(this)]
	{
		if (safe != nullptr)
			safe->change([m = safe->module](instrument::Players &all) { all.leave(m); });
	});
	return lines;
}
