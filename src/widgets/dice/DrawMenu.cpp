// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/dice/DrawMenu.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "style/MenuPlace.h"

using namespace instrument;

namespace
{
	constexpr const char *WHAT[DrawWhatCount] = {"A rhythm and its notes", "The rhythm alone, the notes stay", "The notes alone, the rhythm stays"};
	constexpr const char *DRAWN[DrawWhatCount] = {"Random rhythm and notes", "Random rhythm", "Random notes"};
	constexpr const char *BESIDE[DrawBesideCount] = {"In its silences", "On its strokes"};
}

DrawMenu::DrawMenu(UiContext &context, int t)
	: ui(context), track(t), button(ui::IconId::diceRules, {}, IconButton::Behaviour::momentary)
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

DrawRules &DrawMenu::rules() const { return ui.processor.getSequencerData().drawOf(track); }

DrawMenu::~DrawMenu() { ui.frames.remove(this); }

juce::String DrawMenu::said() const
{
	const auto &draw = rules();
	const int other = draw.track.load();
	const juce::String drawn = DRAWN[draw.what.load()];
	if (other == DrawRules::ALONE)
		return drawn;
	return drawn + (draw.beside.load() == DrawAlong ? ", along with " : ", answering ") + MODULE_NAMES[other] + (draw.follow.load() ? ", drawn again with it" : "");
}

void DrawMenu::frame(double)
{
	const auto &draw = rules();
	button.setToggleState(draw.what.load() != DrawAll || draw.track.load() != DrawRules::ALONE, juce::dontSendNotification);
	button.setTooltip("What the dice draw, and the track they listen to: Feel puts its strokes beside the same one. Now: " + said() + ".");
}

juce::PopupMenu DrawMenu::choices() const
{
	const auto &draw = rules();
	juce::PopupMenu menu;
	menu.addSectionHeader("What is drawn");
	for (int i = 0; i < DrawWhatCount; ++i)
		menu.addItem(What + i, WHAT[i], true, draw.what.load() == i);
	menu.addSectionHeader("Beside another track");
	menu.addItem(Alone, "None", true, draw.track.load() == DrawRules::ALONE);
	for (int t = 0; t < place::SEATED; ++t)
		if (t != track)
			menu.addItem(Other + t, juce::String(MODULE_NAMES[t]) + ", " + ui.modules.saidOf(t), !ui.modules.of(t).playsItself(), draw.track.load() == t);
	menu.addSectionHeader("Where it plays");
	for (int i = 0; i < DrawBesideCount; ++i)
		menu.addItem(Beside + i, BESIDE[i], draw.track.load() != DrawRules::ALONE, draw.beside.load() == i);
	menu.addSectionHeader("When that track is drawn");
	menu.addItem(Follow, "This one is drawn again after it", draw.track.load() != DrawRules::ALONE, draw.follow.load());
	return menu;
}

void DrawMenu::edit(const std::function<void(DrawRules &)> &change)
{
	auto &history = ui.processor.edits();
	history.beginSequence();
	change(rules());
	history.endSequence();
	frame(0.0);
}

void DrawMenu::take(int item)
{
	edit([item](DrawRules &draw)
	{
		if (item == Follow)
			draw.follow.store(!draw.follow.load());
		else if (item >= Alone)
			draw.track.store(item == Alone ? DrawRules::ALONE : item - Other);
		else if (item >= Beside)
			draw.beside.store(item - Beside);
		else if (item >= What)
			draw.what.store(item - What);
	});
}

void DrawMenu::open()
{
	auto menu = choices();
	auto hold = std::make_shared<PatternHold>(ui.processor.getSequencerData(), track);
	menu.showMenuAsync(ui::choiceOptions(button, menu), [hold, self = juce::Component::SafePointer<DrawMenu>(this)](int result)
	{
		if (self != nullptr && result > 0)
			self->take(result);
	});
}
