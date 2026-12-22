// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ParamMenu.h"
#include "../models/ChoiceIconSet.hpp"
#include "../style/MenuPlace.h"

ParamMenu::ParamMenu(UiContext &context, const juce::String &parameterId, juce::Colour colour, int first)
	: ParamControl(context, parameterId, colour), pill(parameterId), names(parameter.getAllValueStrings()), firstChoice(first),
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
	chosen = index;
	pill.setChoice(nameAt(index), iconAt(index));
}

void ParamMenu::choose(int index)
{
	link.setValueAsCompleteGesture(static_cast<float>(index));
	if (onPick)
		onPick();
}

void ParamMenu::open()
{
	juce::PopupMenu menu;
	for (int i = firstChoice; i < names.size(); ++i)
	{
		juce::PopupMenu::Item line(nameAt(i));
		line.setID(i + 1).setTicked(i == chosen).setEnabled(!isHeard || isHeard(i)).setImage(MenuPill::menuIcon(iconAt(i)));
		menu.addItem(std::move(line));
	}
	constexpr int LONG = 14; // lines
	menu.showMenuAsync(ui::menuOptions(pill).withMaximumNumColumns(names.size() > LONG ? 2 : 1).withMinimumNumColumns(names.size() > LONG ? 2 : 1),
		[self = juce::Component::SafePointer<ParamMenu>(this)](int result)
		{
			if (self != nullptr && result > 0)
				self->choose(result - 1);
		});
}
