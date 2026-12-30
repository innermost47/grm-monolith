// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/PatternTools.h"
#include <utility>
#include "PluginProcessor.h"
#include "core/engine/CoreConstants.hpp"
#include "core/feel/FeelConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "widgets/keys/MidiButtonMenu.h"

namespace
{
	constexpr int GAP = 2, LEAST_ROW = 20, MOST_ROW = 28; // px
}

PatternTools::PatternTools(UiContext &context, int module)
	: ui(context), track(module), copy(ui::IconId::copySimple, "Copy this pattern, to paste it in another one, on any track, in any scene"), paste(ui::IconId::clipboard, "Paste a whole pattern over this one"),
	  clone(ui::IconId::duplicate, "Clone this pattern into the next free one"), dice(ui::IconId::stepsDice, "Draw at random, in the key below"), clear(ui::IconId::eraser, "Clear this pattern"),
	  key(context, instrument::ParameterRegistry::modulePrefix(module)), rules(context, module),
	  octaveDown(ui::IconId::caretDown, "The whole pattern an octave down"), down(ui::IconId::minus, "The whole pattern a semitone down"),
	  up(ui::IconId::plus, "The whole pattern a semitone up"), octaveUp(ui::IconId::caretUp, "The whole pattern an octave up"),
	  joins(ui::IconId::diceJoin, "Tied to the dice of the sequencer: one throw draws this track with the others. Off, only its own die draws it"),
	  feel(context, juce::String(instrument::ParameterRegistry::modulePrefix(module)) + instrument::feel::ON, ui::moduleColour(module), ui::IconId::feel, "Feel: while the song plays, this track follows what is played on the others and the inputs"),
	  keep(ui::IconId::keepStrokes, {}, IconButton::Behaviour::momentary)
{
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(module));
	setName(prefix + "pattern_tools");
	const auto add = [&](IconButton &button, const char *name, std::function<void()> click)
	{
		button.setName(prefix + name);
		button.setColour(juce::TextButton::buttonOnColourId, ui::moduleColour(module));
		button.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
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
	MidiButtonMenu::attach(context, dice, instrument::midibutton::Dice + module);
	add(clear, "pattern_clear", acts(SlotMenu::Act::Clear));
	addAndMakeVisible(key);
	addAndMakeVisible(rules);
	add(octaveDown, "pattern_octave_down", moves(-instrument::OCTAVE_SEMITONES));
	add(down, "pattern_down", moves(-1));
	add(up, "pattern_up", moves(1));
	add(octaveUp, "pattern_octave_up", moves(instrument::OCTAVE_SEMITONES));
	const auto toggle = [this](auto field)
	{
		return [this, field]
		{
			rules.edit([field](auto &options) { auto &flag = options.*field; flag.store(!flag.load()); });
			frame(0.0);
		};
	};
	add(joins, "dice_joins", toggle(&instrument::DrawRules::joins));
	MidiButtonMenu::attach(context, joins, instrument::midibutton::Join + module);
	addAndMakeVisible(feel);
	add(keep, "pattern_keep", [this] { if (onKeep) onKeep(); });
	offerKeep(0, 0, false);
	ui.frames.add(this);
	frame(0.0);
}

instrument::DrawRules &PatternTools::draw() const { return ui.processor.getSequencerData().drawOf(track); }

PatternTools::~PatternTools() { ui.frames.remove(this); }

void PatternTools::frame(double)
{
	const auto &options = draw();
	if (joins.getToggleState() != options.joins.load())
		joins.setToggleState(options.joins.load(), juce::dontSendNotification);
	feel.setEnabled(!ui.modules.of(track).isTanpura()); // it keeps its own turn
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
	joins.setEnabled(draws);
	key.setEnabled(draws && inKey);
	for (auto *button : {&octaveDown, &down, &up, &octaveUp})
		button->setEnabled(offer.clear && moves);
}

void PatternTools::setTurning(bool on)
{
	if (dice.getToggleState() != on)
		dice.setToggleState(on, juce::dontSendNotification);
}

void PatternTools::offerKeep(int strokes, int accents, bool asRoll)
{
	const auto now = std::make_tuple(strokes, accents, asRoll);
	if (std::exchange(offered, now) == now)
		return;
	keep.setEnabled(strokes + accents > 0);
	const auto count = [](int many, const char *what) { return juce::String(many) + " " + what + (many == 1 ? "" : "s"); };
	juce::StringArray made;
	if (strokes > 0)
		made.add(count(strokes, "stroke") + " added");
	if (accents > 0)
		made.add("the force of " + count(accents, "written stroke"));
	keep.setTooltip(!made.isEmpty() ? "Keep what Feel has just made here: " + made.joinIntoString(", ") + (asRoll ? ", written in the pattern. Some stand between the steps: the track becomes a roll. One undo gives it back." : ", written in the pattern. One undo takes it away.")
								: juce::String("Keep what Feel adds: the strokes and the rings of gold while the song plays. Nothing to keep now."));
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
	key.setBounds(cell(1, 0).getUnion(cell(1, 4)));
	rules.setVisible(rows() > 1);
	rules.setBounds(cell(1, 5));
	feel.setVisible(rows() > 2);
	feel.setBounds(cell(2, 4));
	keep.setVisible(rows() > 2);
	keep.setBounds(cell(2, 5));
	for (const auto &[button, place] : {std::pair{&octaveDown, 0}, {&down, 1}, {&up, 2}, {&octaveUp, 3}})
	{
		button->setVisible(rows() > 2);
		button->setBounds(cell(2, place));
	}
}
