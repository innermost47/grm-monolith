// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PatternTools.h"
#include "../core/CoreConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "MidiButtonMenu.h"

namespace
{
	constexpr int GAP = 2, LEAST_ROW = 20, MOST_ROW = 28; // px
}

PatternTools::PatternTools(UiContext &context, int module)
	: copy(ui::IconId::copySimple, "Copy this pattern, to paste it in another one, on any track, in any scene"), paste(ui::IconId::clipboard, "Paste a whole pattern over this one"),
	  clone(ui::IconId::duplicate, "Clone this pattern into the next free one"), dice(ui::IconId::stepsDice, "Draw at random, in the key below"), clear(ui::IconId::eraser, "Clear this pattern"),
	  key(context, instrument::ParameterRegistry::modulePrefix(module)), rules(context, module),
	  octaveDown(ui::IconId::caretDown, "The whole pattern an octave down"), down(ui::IconId::minus, "The whole pattern a semitone down"),
	  up(ui::IconId::plus, "The whole pattern a semitone up"), octaveUp(ui::IconId::caretUp, "The whole pattern an octave up")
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
	for (auto *button : {&copy, &paste, &clone, &dice, &clear})
		button->setBounds(cell(0, column++));
	key.setVisible(rows() > 1);
	key.setBounds(cell(1, 0).getUnion(cell(1, COLUMNS - 2)));
	rules.setVisible(rows() > 1);
	rules.setBounds(cell(1, COLUMNS - 1));
	for (const auto &[button, place] : {std::pair{&octaveDown, 0}, {&down, 1}, {&up, 3}, {&octaveUp, 4}})
	{
		button->setVisible(rows() > 2);
		button->setBounds(cell(2, place));
	}
}

void PatternTools::paint(juce::Graphics &g)
{
	if (rows() < ROWS)
		return;
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	g.drawFittedText("Pitch", cell(2, 2), juce::Justification::centred, 1, 0.8f);
}
