// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ParamMenu.h"
#include "models/window/ChoiceIconSet.hpp"
#include "style/MenuPlace.h"
#include "widgets/keys/tuning/PitchMenu.hpp"

ParamMenu::ParamMenu(UiContext &context, const juce::String &parameterId, juce::Colour colour, int first)
	: ParamControl(context, parameterId, colour), pill(parameterId), names(parameter.getAllValueStrings()), firstChoice(first), count(names.size()),
	  link(parameter, [this](float value) { show(juce::roundToInt(value)); })
{
	if (const auto *set = ui::findChoiceIconSet(parameterId.toStdString()))
		icons = set->files;
	pill.setTooltip(parameter.getName(64));
	pill.onClick = [this]
	{
		if (!juce::ModifierKeys::currentModifiers.isPopupMenu())
			open();
	};
	addAndMakeVisible(pill);
	adopt(pill);
	link.sendInitialUpdate();
}

juce::String ParamMenu::nameAt(int index) const { return nameOf ? nameOf(index) : names[index]; }

std::string ParamMenu::iconAt(int index) const
{
	if (iconOf)
		return iconOf(index);
	return index < static_cast<int>(icons.size()) && icons[static_cast<std::size_t>(index)] != nullptr ? icons[static_cast<std::size_t>(index)] : "";
}

void ParamMenu::show(int index)
{
	chosen = lineOf ? lineOf(index) : index;
	const int shown = displayedChoice();
	pill.setChoice(nameAt(shown), iconAt(shown));
}

void ParamMenu::setCount(int choices)
{
	count = juce::jlimit(1, names.size(), choices);
	refresh();
}

void ParamMenu::choose(int index)
{
	if (write)
		write(index);
	else
		link.setValueAsCompleteGesture(static_cast<float>(index));
	if (onPick)
		onPick();
}

void ParamMenu::add(juce::PopupMenu &menu, int index) const
{
	juce::PopupMenu::Item line(nameAt(index));
	line.setID(index + 1).setTicked(index == displayedChoice()).setEnabled(!isHeard || isHeard(index)).setImage(MenuPill::menuIcon(iconAt(index)));
	menu.addItem(std::move(line));
}

void ParamMenu::open()
{
	refresh();
	juce::PopupMenu menu;
	const int plain = pitches >= 0 ? pitches : count;
	for (int i = firstChoice; i < plain; ++i)
		add(menu, i);
	if (pitches >= 0)
		pitchMenu::addPitches(menu, pitches, displayedChoice(), names);
	constexpr int LONG = 14; // lines
	menu.showMenuAsync(ui::choiceOptions(pill, menu).withMaximumNumColumns(plain > LONG ? 2 : 1).withMinimumNumColumns(plain > LONG ? 2 : 1),
		[self = juce::Component::SafePointer<ParamMenu>(this)](int result)
		{
			if (self != nullptr && result > 0)
				self->choose(result - 1);
		});
}
