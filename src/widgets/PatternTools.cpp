// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PatternTools.h"
#include "../core/CoreConstants.hpp"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"

namespace
{
	constexpr int GAP = 2, LEAST_ROW = 20, MOST_ROW = 28; // px
}

PatternTools::PatternTools(int module)
	: copy(ui::IconId::copySimple, "Copy this pattern, to paste it in another one, on any track, in any scene"), paste(ui::IconId::clipboard, "Paste a whole pattern over this one"),
	  clone(ui::IconId::duplicate, "Clone this pattern into the next free one"), dice(ui::IconId::stepsDice, "Random steps"), clear(ui::IconId::eraser, "Clear this pattern"),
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
	add(clear, "pattern_clear", acts(SlotMenu::Act::Clear));
	add(octaveDown, "pattern_octave_down", moves(-instrument::OCTAVE_SEMITONES));
	add(down, "pattern_down", moves(-1));
	add(up, "pattern_up", moves(1));
	add(octaveUp, "pattern_octave_up", moves(instrument::OCTAVE_SEMITONES));
}

void PatternTools::allow(const SlotOffer &offer, bool stepsPlay)
{
	paste.setEnabled(offer.paste);
	clone.setEnabled(offer.clone && offer.clear); // a blank one has nothing to give
	copy.setEnabled(offer.clear);
	clear.setEnabled(offer.clear);
	dice.setEnabled(stepsPlay);
	for (auto *button : {&octaveDown, &down, &up, &octaveUp})
		button->setEnabled(offer.clear);
}

bool PatternTools::hasSecond() const { return getHeight() >= 2 * LEAST_ROW + GAP; }

juce::Rectangle<int> PatternTools::cell(int row, int column) const
{
	const int rows = hasSecond() ? 2 : 1, height = juce::jmin(MOST_ROW, (getHeight() - (rows - 1) * GAP) / rows);
	const int left = column * (getWidth() + GAP) / COLUMNS, right = (column + 1) * (getWidth() + GAP) / COLUMNS - GAP;
	return {left, row * (height + GAP), right - left, height};
}

void PatternTools::resized()
{
	int column = 0;
	for (auto *button : {&copy, &paste, &clone, &dice, &clear})
		button->setBounds(cell(0, column++));
	const bool second = hasSecond();
	for (const auto &[button, place] : {std::pair{&octaveDown, 0}, {&down, 1}, {&up, 3}, {&octaveUp, 4}})
	{
		button->setVisible(second);
		button->setBounds(cell(1, place));
	}
}

void PatternTools::paint(juce::Graphics &g)
{
	if (!hasSecond())
		return;
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.small));
	g.drawFittedText("Pitch", cell(1, 2), juce::Justification::centred, 1, 0.8f);
}
