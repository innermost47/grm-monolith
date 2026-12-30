// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/PlayerButton.h"
#include "PluginProcessor.h"
#include "core/drums/DrumConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "style/MenuPlace.h"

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
		return others.isEmpty() ? juce::String("Its own musician plays it. Tied to another percussion, one musician plays both: one rhythm from the dice, one energy in Feel, two hands in all.")
								: "One musician plays it with " + others + ": one rhythm from the dice, one energy in Feel, two hands in all.";
	};
	addAndMakeVisible(button);
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
		for (const char *id : {instrument::player::ID, "geom", "exciter", instrument::drums::PARAMETER})
			watch.add(juce::String(instrument::ParameterRegistry::modulePrefix(other)) + id);
	frame(0.0);
	ui.frames.add(this);
}

PlayerButton::~PlayerButton() { ui.frames.remove(this); }

void PlayerButton::frame(double)
{
	if (!watch.moved())
		return;
	button.setToggleState(links.read().shares(module), juce::dontSendNotification);
	button.setVisible(links.parts()[static_cast<std::size_t>(module)].percussion); // no hand is free on a sitar or a flute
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
	const auto parts = links.parts();
	juce::PopupMenu lines;
	bool any = false;
	lines.addSectionHeader("One musician plays " + ui.modules.nameOf(module) + " and");
	for (int other = 0; other < instrument::NUM_MODULES; ++other)
	{
		if (other == module || !parts[static_cast<std::size_t>(other)].percussion)
			continue;
		any = true;
		const juce::String letter(instrument::MODULE_NAMES[other]), name = ui.modules.nameOf(other);
		const bool tied = players.together(module, other);
		lines.addItem(name == letter ? letter : letter + ": " + name, true, tied, [safe = juce::Component::SafePointer<PlayerButton>(this), other, tied]
		{
			if (safe != nullptr)
				safe->change([m = safe->module, other, tied](instrument::Players &all) { tied ? all.leave(other) : all.join(m, other); });
		});
	}
	if (!any)
		lines.addItem("No other percussion here", false, false, nullptr);
	lines.addSeparator();
	lines.addItem("Its own musician", players.shares(module), !players.shares(module), [safe = juce::Component::SafePointer<PlayerButton>(this)]
	{
		if (safe != nullptr)
			safe->change([m = safe->module](instrument::Players &all) { all.leave(m); });
	});
	return lines;
}
