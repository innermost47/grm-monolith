// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PatternTools.h"
#include "../PluginProcessor.h"
#include "../core/CoreConstants.hpp"
#include "../core/DiceConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "MidiButtonMenu.h"

namespace
{
	constexpr int GAP = 2, LEAST_ROW = 20, MOST_ROW = 28; // px
}

PatternTools::PatternTools(UiContext &context, int module)
	: ui(context), rides(context.processor.getSequencerData().tracks[static_cast<std::size_t>(module)].draw.wave),
	  joined(context.processor.getSequencerData().tracks[static_cast<std::size_t>(module)].draw.joins), copy(ui::IconId::copySimple, "Copy this pattern, to paste it in another one, on any track, in any scene"), paste(ui::IconId::clipboard, "Paste a whole pattern over this one"),
	  clone(ui::IconId::duplicate, "Clone this pattern into the next free one"), dice(ui::IconId::stepsDice, "Draw at random, in the key below"), clear(ui::IconId::eraser, "Clear this pattern"),
	  key(context, instrument::ParameterRegistry::modulePrefix(module)), rules(context, module),
	  octaveDown(ui::IconId::caretDown, "The whole pattern an octave down"), down(ui::IconId::minus, "The whole pattern a semitone down"),
	  up(ui::IconId::plus, "The whole pattern a semitone up"), octaveUp(ui::IconId::caretUp, "The whole pattern an octave up"),
	  wave(ui::IconId::diceWave, "Ride the wave: each throw goes on from the one before, up to its knob, then down again, with the other tracks that ride it"),
	  joins(ui::IconId::diceJoin, "Follow the dice of the sequencer: its die and the dice that play by themselves throw this track too"),
	  intensity(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::dice::FLOOR_ID, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::dice::INTENSITY_ID, ui::moduleColour(module))
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	setName(prefix + "pattern_tools");
	const auto add = [&](IconButton &button, const char *name, std::function<void()> click)
	{
		button.setName(prefix + name);
		button.onClick = std::move(click);
		button.setMouseClickGrabsKeyboardFocus(false); // the notes keep the arrows
		addAndMakeVisible(button);
	};
	const auto acts = [this](SlotMenu::Act wanted) { return [this, wanted] { if (onAct) onAct(wanted); }; };
	const auto moves = [this](int semitones) { return [this, semitones] { if (onTranspose) onTranspose(semitones); }; };
	add(copy, "pattern_copy", acts(SlotMenu::Act::Copy));
	add(paste, "pattern_paste", acts(SlotMenu::Act::Paste));
	add(clone, "pattern_clone", acts(SlotMenu::Act::Clone));
	add(dice, "pattern_dice", [this] { if (onDice) onDice(); });
	dice.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
	dice.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	MidiButtonMenu::attach(context, dice, instrument::midibutton::Dice + module);
	add(clear, "pattern_clear", acts(SlotMenu::Act::Clear));
	addAndMakeVisible(key);
	addAndMakeVisible(rules);
	add(octaveDown, "pattern_octave_down", moves(-instrument::OCTAVE_SEMITONES));
	add(down, "pattern_down", moves(-1));
	add(up, "pattern_up", moves(1));
	add(octaveUp, "pattern_octave_up", moves(instrument::OCTAVE_SEMITONES));
	add(wave, "dice_rides", [this] { rides.store(!rides.load()); frame(0.0); });
	wave.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
	wave.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	add(joins, "dice_joins", [this] { joined.store(!joined.load()); frame(0.0); });
	joins.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
	joins.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	MidiButtonMenu::attach(context, joins, instrument::midibutton::Join + module);
	intensity.getHigh().setCaption("Dice intensity");
	intensity.getHigh().getSlider().setTooltip("Intensity of the next notes that the dice draw: few and soft, or many and strong. On the wave, how high it takes them. Right-click: MIDI Learn.");
	intensity.getLow().setCaption("Lowest on the wave");
	intensity.getLow().getSlider().setTooltip("How low the wave takes the intensity of this track. Right-click: MIDI Learn.");
	addAndMakeVisible(intensity);
	intensity.setMover([this, module]() -> std::optional<float>
	{
		if (!rides.load())
			return {};
		return static_cast<float>(ui.processor.diceWave().intensity(module));
	});
	ui.frames.add(this);
	frame(0.0);
}

PatternTools::~PatternTools() { ui.frames.remove(this); }

void PatternTools::frame(double)
{
	if (wave.getToggleState() != rides.load())
		wave.setToggleState(rides.load(), juce::dontSendNotification);
	intensity.useLow(rides.load());
	if (joins.getToggleState() != joined.load())
		joins.setToggleState(joined.load(), juce::dontSendNotification);
}

void PatternTools::allow(const SlotOffer &offer, bool draws, bool inKey, bool moves, const juce::String &followers)
{
	dice.setTooltip("Draw at random, in the key below" + (followers.isEmpty() ? juce::String() : ". Drawn after it, since they follow it: " + followers) + ".");
	paste.setEnabled(offer.paste);
	clone.setEnabled(offer.clone && offer.clear); // a blank one has nothing to give
	copy.setEnabled(offer.clear);
	clear.setEnabled(offer.clear);
	dice.setEnabled(draws);
	rules.setEnabled(draws);
	wave.setEnabled(draws);
	joins.setEnabled(draws);
	intensity.setEnabled(draws);
	key.setEnabled(draws && inKey);
	for (auto *button : {&octaveDown, &down, &up, &octaveUp})
		button->setEnabled(offer.clear && moves);
}

void PatternTools::setTurning(bool on)
{
	if (dice.getToggleState() != on)
		dice.setToggleState(on, juce::dontSendNotification);
}

int PatternTools::rows() const { return juce::jlimit(1, ROWS, (getHeight() + GAP) / (LEAST_ROW + GAP)); }

juce::Rectangle<int> PatternTools::cell(int row, int column) const
{
	const int height = juce::jmin(MOST_ROW, (getHeight() - (rows() - 1) * GAP) / rows());
	const int left = column * (getWidth() + GAP) / COLUMNS, right = (column + 1) * (getWidth() + GAP) / COLUMNS - GAP;
	return {left, row * (height + GAP), right - left, height};
}

void PatternTools::resized()
{
	int column = 0;
	for (auto *button : {&copy, &paste, &clone, &clear})
		button->setBounds(cell(0, column++));
	dice.setBounds(cell(0, column));
	joins.setBounds(cell(0, column + 1));
	key.setVisible(rows() > 1);
	key.setBounds(cell(1, 0).getUnion(cell(1, 3)));
	rules.setVisible(rows() > 1);
	rules.setBounds(cell(1, 4));
	intensity.setVisible(rows() > 1);
	intensity.setBounds(cell(1, 5).getUnion(cell(rows() - 1, 5)));
	wave.setVisible(rows() > 2);
	wave.setBounds(cell(2, 4));
	for (const auto &[button, place] : {std::pair{&octaveDown, 0}, {&down, 1}, {&up, 2}, {&octaveUp, 3}})
	{
		button->setVisible(rows() > 2);
		button->setBounds(cell(2, place));
	}
}
