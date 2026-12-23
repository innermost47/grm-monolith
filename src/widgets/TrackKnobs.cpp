// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TrackKnobs.h"
#include "../PluginProcessor.h"
#include "../core/GestureTargets.h"
#include "../core/ParameterRegistry.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/IconLibrary.h"

using instrument::GestureTargets;

namespace
{
	juce::String idOf(int track, int target) { return instrument::ParameterRegistry::modulePrefix(track) + instrument::ParameterRegistry::lfoTargetSuffix(target); }
}

float TrackKnobs::travel(int target) const
{
	const auto *value = ui.state.getRawParameterValue(idOf(track, target));
	return value != nullptr ? GestureTargets::travel(target, value->load()) : 0.0f;
}

juce::String TrackKnobs::describe(int target, float travel) const
{
	const juce::String label = control(target).label;
	if (GestureTargets::isSwitch(target))
		return label + (travel >= 0.5f ? " on" : " off");
	const auto *parameter = ui.state.getParameter(idOf(track, target));
	return label + " " + (parameter != nullptr ? ui::formatCompactSliderValue(GestureTargets::value(target, travel), parameter->getLabel())
											   : juce::String(juce::roundToInt(100.0f * travel)) + " %");
}

void TrackKnobs::fill(juce::PopupMenu &menu, const instrument::Phrase &phrase) const
{
	const auto &icons = IconLibrary::getInstance();
	for (int t = instrument::LfoNone + 1; t < instrument::LfoRateBase; ++t)
	{
		const auto knob = control(t);
		const bool drawn = !phrase.curve(t).empty();
		if (!knob.heard && !drawn)
			continue;
		juce::PopupMenu::Item item(juce::String(knob.label) + (drawn ? juce::String::fromUTF8("  \xe2\x80\xa2") : juce::String()));
		item.itemID = t;
		item.colour = juce::Colour(knob.heard ? ui::palette().warmWhite : ui::palette().mediumGrey);
		auto image = std::make_unique<juce::DrawablePath>();
		if (const auto *icon = icons.find(ui::targetIcon(knob.meaning)))
			image->setPath(icon->outline);
		image->setFill(item.colour);
		item.image = std::move(image);
		menu.addItem(item);
	}
}
