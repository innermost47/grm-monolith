// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "DiceDeck.h"
#include "../PluginProcessor.h"
#include "../core/DiceConstants.hpp"
#include "../style/MenuPlace.h"
#include "MidiButtonMenu.h"

namespace dice = instrument::dice;
namespace midibutton = instrument::midibutton;

namespace
{
	enum : int { STOPS = 1 }; // or a number of bars; clear of MIDI Learn
}

DiceDeck::DiceDeck(UiContext &context)
	: ui(context), data(context.processor.getSequencerData()),
	  dice(ui::IconId::stepsDice, "Random notes on every track that follows these dice and plays its steps, or has a blank roll, in one key."),
	  itself(ui::IconId::diceAuto, "The dice play by themselves", IconButton::Behaviour::momentary),
	  rest(ui::IconId::waveRest, "Take the wave back to its start", IconButton::Behaviour::momentary),
	  length(context, instrument::dice::WAVE_ID, juce::Colour(ui::palette().gold), ParamKnob::Value::Beside)
{
	setName("Dice deck");
	const auto add = [this](IconButton &button, const char *name, int which, std::function<void()> click)
	{
		button.setName(name);
		button.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold));
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
		button.onClick = std::move(click);
		MidiButtonMenu::attach(ui, button, which);
		addAndMakeVisible(button);
	};
	add(dice, "random_all", midibutton::DiceAll, [this] { if (onThrow) onThrow(); });
	add(itself, "dice_auto", midibutton::DiceAuto, [this] { data.diceAuto.store(!data.diceAuto.load()); frame(0.0); });
	add(rest, "wave_rest", midibutton::WaveRest, [this] { data.waveRest.store(true); });
	itself.onMenu = [this] { choosePace(); };
	rest.onMenu = [this] { chooseRest(); };
	length.setCaption("Length of the wave");
	length.setText([](double throws) { return juce::String(juce::roundToInt(throws)); });
	length.setHelp("Length of the wave, in throws: it rises, comes down and rests. Right-click: MIDI Learn.");
	addAndMakeVisible(length);
	ui.frames.add(this);
	frame(0.0);
}

DiceDeck::~DiceDeck() { ui.frames.remove(this); }

void DiceDeck::frame(double)
{
	const auto light = [](IconButton &button, bool on)
	{
		if (button.getToggleState() != on)
			button.setToggleState(on, juce::dontSendNotification);
	};
	light(dice, ui.processor.dicePads().isTurning(midibutton::DiceAll));
	light(itself, data.diceAuto.load());
	itself.setTooltip("The dice play by themselves: every " + juce::String(data.diceEvery.load()) + " bars, some of the tracks that follow them go on from what they play, on the wave or not. The right-click menu changes the pace.");
	rest.setTooltip(juce::String("Take the wave back to its start: the next throw is a calm one. ") + (data.waveStops.load() ? "A stop does it too" : "A stop leaves the wave where it is") + ", as the right-click menu says.");
}

void DiceDeck::show(IconButton &button, int which, juce::PopupMenu menu, std::function<void(int)> act)
{
	const auto more = MidiButtonMenu::extra(ui, button, button.getLocalBounds(), which);
	menu.addSeparator();
	more.add(menu);
	menu.showMenuAsync(ui::choiceOptions(button, menu), [safe = juce::Component::SafePointer<DiceDeck>(this), more, act = std::move(act)](int chosen)
	{
		if (safe == nullptr || chosen <= 0)
			return;
		act(chosen);
		more.act(chosen);
		safe->frame(0.0);
	});
}

void DiceDeck::choosePace()
{
	juce::PopupMenu menu;
	menu.addSectionHeader("New notes every");
	for (const int bars : dice::EVERY)
		menu.addItem(bars, juce::String(bars) + " bars", true, data.diceEvery.load() == bars);
	show(itself, midibutton::DiceAuto, menu, [this](int chosen)
	{
		if (chosen <= dice::EVERY[std::size(dice::EVERY) - 1])
			data.diceEvery.store(chosen);
	});
}

void DiceDeck::chooseRest()
{
	juce::PopupMenu menu;
	menu.addItem(STOPS, "A stop takes the wave back to its start", true, data.waveStops.load());
	show(rest, midibutton::WaveRest, menu, [this](int chosen)
	{
		if (chosen == STOPS)
			data.waveStops.store(!data.waveStops.load());
	});
}

int DiceDeck::widthFor(int side) { return 5 * side + 3 * GAP; }

void DiceDeck::resized()
{
	auto row = getLocalBounds();
	const int side = getHeight();
	dice.setBounds(row.removeFromRight(side));
	row.removeFromRight(GAP);
	itself.setBounds(row.removeFromRight(side));
	row.removeFromRight(GAP);
	rest.setBounds(row.removeFromRight(side));
	row.removeFromRight(GAP);
	length.setBounds(row);
}
