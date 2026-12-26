// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DrawMenu.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../style/MenuPlace.h"

using namespace instrument;

namespace
{
	constexpr const char *WHAT[DrawWhatCount] = {"A rhythm and its notes", "The rhythm alone, the notes stay", "The notes alone, the rhythm stays"};
	constexpr const char *DRAWN[DrawWhatCount] = {"Random rhythm and notes", "Random rhythm", "Random notes"};
	constexpr const char *BESIDE[DrawBesideCount] = {"In its silences", "On its strokes"};
}

DrawMenu::DrawMenu(UiContext &context, int t)
	: ui(context), track(t), rules(context.processor.getSequencerData().tracks[static_cast<std::size_t>(t)].draw), button(ui::IconId::settings, {}, IconButton::Behaviour::momentary)
{
	const juce::String prefix(ParameterRegistry::modulePrefix(t));
	setName(prefix + "draw_rules");
	button.setName(prefix + "draw_menu");
	button.setMouseClickGrabsKeyboardFocus(false);
	button.onClick = [this] { open(); };
	addAndMakeVisible(button);
	ui.frames.add(this);
	frame(0.0);
}

DrawMenu::~DrawMenu() { ui.frames.remove(this); }

juce::String DrawMenu::said() const
{
	const int other = rules.track.load();
	const juce::String drawn = DRAWN[rules.what.load()];
	if (other == DrawRules::ALONE)
		return drawn;
	return drawn + (rules.beside.load() == DrawAlong ? ", along with " : ", answering ") + MODULE_NAMES[other] + (rules.follow.load() ? ", drawn again with it" : "");
}

void DrawMenu::frame(double)
{
	button.setToggleState(rules.what.load() != DrawAll || rules.track.load() != DrawRules::ALONE, juce::dontSendNotification);
	button.setTooltip("What the dice draw, and the track they listen to. Now: " + said() + ".");
}

juce::PopupMenu DrawMenu::choices() const
{
	juce::PopupMenu menu;
	menu.addSectionHeader("What is drawn");
	for (int i = 0; i < DrawWhatCount; ++i)
		menu.addItem(What + i, WHAT[i], true, rules.what.load() == i);
	menu.addSectionHeader("Beside another track");
	menu.addItem(Alone, "None", true, rules.track.load() == DrawRules::ALONE);
	for (int t = 0; t < place::SEATED; ++t)
		if (t != track)
			menu.addItem(Other + t, juce::String(MODULE_NAMES[t]) + ", " + ui.modules.saidOf(t), !ui.modules.of(t).playsItself(), rules.track.load() == t);
	menu.addSectionHeader("Where it plays");
	for (int i = 0; i < DrawBesideCount; ++i)
		menu.addItem(Beside + i, BESIDE[i], rules.track.load() != DrawRules::ALONE, rules.beside.load() == i);
	menu.addSectionHeader("When that track is drawn");
	menu.addItem(Follow, "This one is drawn again after it", rules.track.load() != DrawRules::ALONE, rules.follow.load());
	return menu;
}

void DrawMenu::take(int item)
{
	if (item == Follow)
		rules.follow.store(!rules.follow.load());
	else if (item >= Alone)
		rules.track.store(item == Alone ? DrawRules::ALONE : item - Other);
	else if (item >= Beside)
		rules.beside.store(item - Beside);
	else if (item >= What)
		rules.what.store(item - What);
	frame(0.0);
}

void DrawMenu::open()
{
	auto menu = choices();
	menu.showMenuAsync(ui::choiceOptions(button, menu), [self = juce::Component::SafePointer<DrawMenu>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->take(result);
	});
}
