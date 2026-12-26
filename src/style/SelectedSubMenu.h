// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

namespace ui
{
	// JUCE needs an ID to scroll to a parent row. Keep that ID from making the parent a command.
	class SelectedSubMenu final : public juce::PopupMenu::CustomComponent
	{
	public:
		explicit SelectedSubMenu(int rowHeight) : CustomComponent(false), height(rowHeight)
		{
			setInterceptsMouseClicks(false, false);
		}

		void getIdealSize(int &width, int &idealHeight) override
		{
			getLookAndFeel().getIdealPopupMenuItemSize(getItem()->text, false, height, width, idealHeight);
		}

		void paint(juce::Graphics &g) override
		{
			const auto &item = *getItem();
			getLookAndFeel().drawPopupMenuItem(g, getLocalBounds(), false, item.isEnabled, isItemHighlighted(), true, true, item.text, {}, nullptr, nullptr);
		}

	private:
		const int height;
	};
}
