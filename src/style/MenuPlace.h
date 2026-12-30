// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "style/SelectedSubMenu.h"

namespace ui
{
	inline constexpr const char *CONTENT_NAME = "Monolith content";

	// Where menus open: inside the drawn window, so that they share its scale.
	inline juce::Component *popupParent(juce::Component &from)
	{
		for (auto *parent = from.getParentComponent(); parent != nullptr; parent = parent->getParentComponent())
			if (parent->getName() == CONTENT_NAME)
				return parent;
		return from.findParentComponentOfClass<juce::AudioProcessorEditor>();
	}

	inline constexpr int MENU_ROW = 32;

	inline juce::PopupMenu::Options menuOptions(juce::Component &target)
	{
		return juce::PopupMenu::Options().withTargetComponent(&target).withParentComponent(popupParent(target)).withStandardItemHeight(MENU_ROW).withMinimumWidth(target.getWidth());
	}

	// JUCE passes the same initial ID to each submenu. Mark the path to the selected leaf.
	inline int selectedPath(juce::PopupMenu &menu, int height)
	{
		for (juce::PopupMenu::MenuItemIterator row(menu); row.next();)
		{
			auto &item = row.getItem();
			if (item.subMenu != nullptr)
			{
				const int child = selectedPath(*item.subMenu, height);
				if (child == 0)
					continue;
				item.setTicked(true).setID(child);
				item.customComponent = new SelectedSubMenu(height);
				return child;
			}
			if (item.isTicked)
			{
				// Action-only rows share JUCE's default ID (-1).
				if (item.action && item.itemID == -1)
					item.setID(-2);
				return item.itemID;
			}
		}
		return 0;
	}

	inline juce::PopupMenu::Options choiceOptions(juce::PopupMenu &menu, const juce::PopupMenu::Options &options)
	{
		const int id = selectedPath(menu, options.getStandardItemHeight());
		return options.withItemThatMustBeVisible(id).withInitiallySelectedItem(id);
	}

	inline juce::PopupMenu::Options choiceOptions(juce::Component &target, juce::PopupMenu &menu)
	{
		return choiceOptions(menu, menuOptions(target));
	}
}
