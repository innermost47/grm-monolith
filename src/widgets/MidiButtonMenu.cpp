// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MidiButtonMenu.h"
#include "Deletion.h"
#include "../style/MenuPlace.h"
#include "../PluginProcessor.h"

using instrument::MidiButtons;
namespace midibutton = instrument::midibutton;

namespace
{
	enum : int { LEARN = 100, LEARN_LATCH, LEARN_TRIGGER, LATCH, TRIGGER, FORGET, CANCEL }; // clear of those of the menus it goes under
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
		if (buttons.learned() == which)
		{
			menu.addItem(CANCEL, "Cancel MIDI Learn");
			return;
		}

		const bool linked = buttons.isLinked(which);
		const auto pad = buttons.padOf(which);
		if (midibutton::isLasting(which))
		{
			const bool trigger = buttons.triggers(which);
			menu.addSectionHeader(linked ? "MIDI Learn - " + pad : juce::String("MIDI Learn"));
			menu.addItem(linked ? LATCH : LEARN_LATCH, linked ? "Latch" : "Learn as Latch", true, !trigger);
			menu.addItem(linked ? TRIGGER : LEARN_TRIGGER, linked ? "Trigger" : "Learn as Trigger", true, trigger);
			if (!linked)
				return;
			menu.addSeparator();
			menu.addItem(LEARN, "Reassign");
		}
		else
			menu.addItem(LEARN, "MIDI Learn: hit a pad, or move a control");
		if (linked)
			menu.addItem(FORGET, "Forget " + pad);
	};
	more.act = [&ui, &target, area, which](int chosen)
	{
		auto &learn = ui.processor.getMidiLearnManager();
		auto &buttons = learn.buttons();
		if (chosen == CANCEL && buttons.learned() == which)
			buttons.cancel();
		else if (chosen == LEARN || chosen == LEARN_LATCH || chosen == LEARN_TRIGGER)
		{
			learn.learnButton(which, chosen == LEARN ? buttons.triggers(which) : chosen == LEARN_TRIGGER);
			ui.markLearning(target, area);
		}
		else if (chosen == LATCH || chosen == TRIGGER)
			buttons.setTriggers(which, chosen == TRIGGER);
		else if (chosen == FORGET)
			Deletion::ask(ui, target, "MIDI Learn", "Forget " + buttons.padOf(which) + " for this button only?" + Deletion::UNDO, [&ui, which]
			{
				ui.processor.getMidiLearnManager().buttons().forget(which);
				ui.processor.edits().captureMappings();
			}, "Forget");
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
	menu.showMenuAsync(ui::choiceOptions(menu, juce::PopupMenu::Options().withTargetComponent(&target).withTargetScreenArea(target.localAreaToGlobal(area))),
					   [safe = juce::Component::SafePointer<juce::Component>(&target), items](int chosen)
					   {
						   if (safe != nullptr && chosen > 0)
							   items.act(chosen);
					   });
}

void MidiButtonMenu::attach(UiContext &ui, IconButton &button, int which)
{
	if (midibutton::isDice(which) || which == midibutton::WaveRest)
		button.watchStrikes(ui.frames, ui.processor.getMidiLearnManager().buttons().strikes(which));
	button.onMenu = [&ui, &button, which] { show(ui, button, button.getLocalBounds(), which); };
	button.moreTip = [&ui, which] { return tip(ui, which); };
}
