// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/SlotMenu.h"

void SlotMenu::show(SlotRow &row, int slot, const SlotOffer &offer, std::function<void(Act)> then, MenuExtra extra)
{
	juce::PopupMenu menu;
	menu.addSectionHeader(offer.title);
	menu.addItem(static_cast<int>(Act::Copy), "Copy");
	menu.addItem(static_cast<int>(Act::Paste), "Paste", offer.paste);
	menu.addItem(static_cast<int>(Act::Clone), "Clone to the next free one", offer.clone);
	menu.addSeparator();
	if (offer.spread.isNotEmpty())
	{
		menu.addItem(static_cast<int>(Act::Spread), offer.spread);
		menu.addSeparator();
	}
	menu.addItem(static_cast<int>(Act::Clear), "Clear", offer.clear);
	if (extra.add)
	{
		menu.addSeparator();
		extra.add(menu);
	}
	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&row).withTargetScreenArea(row.localAreaToGlobal(row.slotBounds(slot).toNearestInt())),
					   [safe = juce::Component::SafePointer<SlotRow>(&row), then = std::move(then), extra = std::move(extra)](int result)
					   {
						   if (safe == nullptr || result <= 0)
							   return;
						   if (result <= static_cast<int>(Act::Spread))
							   then(static_cast<Act>(result));
						   else
							   extra.act(result);
					   });
}
