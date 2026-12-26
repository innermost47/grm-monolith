// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RecordMenu.h"
#include "../PluginProcessor.h"
#include "../style/MenuPlace.h"

RecordMenu::RecordMenu(UiContext &context) : ui(context), button(ui::IconId::overdub, "Record mode", IconButton::Behaviour::momentary, ui::IconId::rewrite)
{
	setName("Record modes");
	button.setName("Record mode");
	button.setMouseClickGrabsKeyboardFocus(false);
	button.setColour(juce::TextButton::buttonOnColourId, button.findColour(juce::TextButton::buttonColourId)); // the icon alone tells them apart
	button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().terracotta));
	button.onClick = [this] { open(); };
	addAndMakeVisible(button);
	ui.frames.add(this);
	frame(0.0);
}

RecordMenu::~RecordMenu() { ui.frames.remove(this); }

void RecordMenu::frame(double)
{
	const bool rewrites = ui.view.recordRewrites.load();
	if (button.getToggleState() != rewrites)
		button.setToggleState(rewrites, juce::dontSendNotification);
	button.setTooltip(juce::String(rewrites ? "Rewrite: a bar starts again from nothing as soon as the composer plays in it; the others stay." : "Overdub: what the composer plays is added to what is there.") +
		(ui.view.recordGrid.load() ? " On the grid." : " As it is played."));
}

juce::PopupMenu RecordMenu::choices() const
{
	const bool rewrites = ui.view.recordRewrites.load();
	juce::PopupMenu menu;
	menu.addSectionHeader("What is recorded");
	menu.addItem(Overdub, "Overdub: added to what is there", true, !rewrites);
	menu.addItem(Rewrite, "Rewrite: each bar that is played in starts again", true, rewrites);
	menu.addSeparator();
	menu.addItem(Grid, "On the grid of the track", true, ui.view.recordGrid.load());
	return menu;
}

void RecordMenu::take(int item)
{
	if (item == Grid)
		ui.view.recordGrid.store(!ui.view.recordGrid.load());
	else
		ui.view.recordRewrites.store(item == Rewrite);
	frame(0.0);
}

void RecordMenu::open()
{
	auto menu = choices();
	menu.showMenuAsync(ui::choiceOptions(button, menu), [self = juce::Component::SafePointer<RecordMenu>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->take(result);
	});
}
