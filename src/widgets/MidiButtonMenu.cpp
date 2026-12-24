// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MidiButtonMenu.h"
#include "../PluginProcessor.h"

using instrument::MidiButtons;
namespace midibutton = instrument::midibutton;

namespace
{
	enum : int { LEARN = 100, LATCH, TRIGGER, FORGET }; // clear of those of the menus it goes under
}

juce::String MidiButtonMenu::tip(UiContext &ui, int which)
{
	const auto pad = ui.processor.getMidiLearnManager().buttons().padOf(which);
	return pad.isEmpty() ? " Right-click: MIDI Learn." : " Pressed by " + pad + ".";
}

MenuExtra MidiButtonMenu::extra(UiContext &ui, juce::Component &target, juce::Rectangle<int> area, int which)
{
	MenuExtra more;
	more.add = [&ui, which](juce::PopupMenu &menu)
	{
		const auto &buttons = ui.processor.getMidiLearnManager().buttons();
		const bool dice = midibutton::isDice(which), triggers = buttons.triggers(which);
		menu.addItem(LEARN, buttons.learned() == which ? "Cancel MIDI Learn" : "MIDI Learn: hit a pad, or move a control");
		if (midibutton::isLasting(which))
		{
			menu.addItem(LATCH, dice ? "Latch: a hit starts it, new notes at every loop, the next hit stops it" : "Latch: a hit turns it on, the next one off", true, !triggers);
			menu.addItem(TRIGGER, dice ? "Trigger: new notes once a hit" : "Trigger: on while the pad is held", true, triggers);
		}
		if (buttons.isLinked(which))
			menu.addItem(FORGET, "Forget " + buttons.padOf(which));
	};
	more.act = [&ui, &target, area, which](int chosen)
	{
		auto &learn = ui.processor.getMidiLearnManager();
		auto &buttons = learn.buttons();
		if (chosen == LEARN && buttons.learned() == which)
			buttons.cancel();
		else if (chosen == LEARN)
		{
			learn.learnButton(which);
			ui.markLearning(target, area);
		}
		else if (chosen == LATCH || chosen == TRIGGER)
			buttons.setTriggers(which, chosen == TRIGGER);
		else if (chosen == FORGET)
			buttons.forget(which);
		ui.processor.edits().captureMappings();
	};
	return more;
}

void MidiButtonMenu::show(UiContext &ui, juce::Component &target, juce::Rectangle<int> area, int which)
{
	const auto items = extra(ui, target, area, which);
	juce::PopupMenu menu;
	menu.addSectionHeader(MidiButtons::nameOf(which));
	items.add(menu);
	menu.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&target).withTargetScreenArea(target.localAreaToGlobal(area)),
					   [safe = juce::Component::SafePointer<juce::Component>(&target), items](int chosen)
					   {
						   if (safe != nullptr && chosen > 0)
							   items.act(chosen);
					   });
}

void MidiButtonMenu::attach(UiContext &ui, IconButton &button, int which)
{
	button.onMenu = [&ui, &button, which] { show(ui, button, button.getLocalBounds(), which); };
	button.moreTip = [&ui, which] { return tip(ui, which); };
}
