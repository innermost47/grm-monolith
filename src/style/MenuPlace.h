// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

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
}
