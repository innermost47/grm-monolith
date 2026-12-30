// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/RecordMenu.h"
#include "PluginProcessor.h"
#include "style/MenuPlace.h"

namespace
{
	constexpr const char *MODES[] = {
		"From the first note of each bar",
		"From the first note of each loop",
		"From the first note until recording stops",
		"From the start, even in silence"
	};
	static_assert(std::size(MODES) == static_cast<int>(instrument::RewriteMode::Count));
}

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
	const auto mode = rewrites ? juce::String("Rewrite as the playhead moves. ") + MODES[ui.view.rewriteMode.load()]
							   : juce::String("Overdub: what the artist plays is added to what is there");
	button.setTooltip(mode + (ui.view.recordGrid.load() ? ". On the grid." : ". As it is played."));
}

juce::PopupMenu RecordMenu::choices() const
{
	const bool rewrites = ui.view.recordRewrites.load();
	juce::PopupMenu menu;
	menu.addSectionHeader("What is recorded");
	menu.addItem(Overdub, "Overdub: added to what is there", true, !rewrites);
	menu.addSectionHeader("Rewrite as the playhead moves");
	for (int i = 0; i < static_cast<int>(std::size(MODES)); ++i)
		menu.addItem(Rewrite + i, MODES[i], true, rewrites && ui.view.rewriteMode.load() == i);
	menu.addSeparator();
	menu.addItem(Grid, "On the grid of the track", true, ui.view.recordGrid.load());
	return menu;
}

void RecordMenu::take(int item)
{
	if (item == Grid)
		ui.view.recordGrid.store(!ui.view.recordGrid.load());
	else if (item == Overdub)
		ui.view.recordRewrites.store(false);
	else if (juce::isPositiveAndBelow(item - Rewrite, static_cast<int>(std::size(MODES))))
	{
		ui.view.rewriteMode.store(item - Rewrite);
		ui.view.recordRewrites.store(true);
	}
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
