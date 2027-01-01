// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongDicePanel.h"
#include <utility>
#include "core/player/speech/SpokenSounds.h"
#include "models/window/ui.hpp"

using instrument::RhymeScheme;
using instrument::SpokenSounds;
using instrument::Tongue;

namespace
{
	constexpr int TITLE = 24, BUTTON = 26, GAP = 6, TOLD = 28, RENEW = 104; // px
	constexpr const char *PLACES[] = {"Struck on the first", "Struck on the second", "Struck on the third from the end", "Struck before the last", "Struck on the last", "Struck where each word wants"};

	constexpr const char *REASONS[][2] = {{"", ""},
										  {"Every line is locked: the dice write four more, under them.", "The padlock of a line, open, lets them change it."},
										  {"Every line is locked, and the page is full.", "Open the padlock of a line to roll its words."},
										  {"The notes of this roll are locked.", "Open their padlock, over the roll, to roll the words."}};

	juce::String signs(const Tongue::Sounds &all, const char *between = "")
	{
		juce::String text;
		for (const auto one : all)
			text << (text.isEmpty() ? "" : between) << juce::String::fromUTF8(SpokenSounds::at(one).symbol);
		return text;
	}
}

SongDicePanel::SongDicePanel(juce::Colour ink)
{
	const auto &p = ui::palette();
	setName("Dice of the words");
	renew.setName("New words each turn");
	verse.onClick = [this] { onVerse(); };
	tongue.onClick = [this] { onTongue(); };
	more.onClick = [this] { onMore(); };
	renew.onClick = [this] { onRenew(!shown.renews); };
	renew.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	renew.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	bols.onClick = [this] { onBols(); };
	bols.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	bols.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	rhymes.setLit(ink, juce::Colour(p.obsidian));
	rhymes.onChoose = [this](int one) { onScheme(static_cast<RhymeScheme>(one)); };
	for (auto *button : {&verse, &tongue, &more, &renew, &bols})
	{
		button->setMouseClickGrabsKeyboardFocus(false);
		addAndMakeVisible(button);
	}
	addAndMakeVisible(rhymes);
	explain();
	show({}, Shut::Open, true);
}

// What each of them does or, all greyed, what opens them again.
void SongDicePanel::explain()
{
	const juce::String why = REASONS[static_cast<int>(shut)][0] + juce::String(" ") + REASONS[static_cast<int>(shut)][1];
	const bool closed = shut == Shut::Full || shut == Shut::Notes;
	const auto say = [&](juce::SettableTooltipClient &one, const char *does) { one.setTooltip(closed ? why : juce::String(does)); };
	say(verse, "Other words, in the same tongue. The lines that are locked stay, and are still answered.");
	say(tongue, "Another tongue, that nobody speaks: its sounds, its syllables, its words. And a verse said in it.");
	say(bols, "What tabla players say: each note is a stroke, and says its name. Tongue goes back to words.");
	say(more, room ? "Four more lines under the song, in the same tongue, that answer each other. Those that are there stay as they are."
				   : "The page is full: some of its lines have to go before others come");
	say(renew, shut == Shut::Lines ? "Every line is locked: none of them can change. Open the padlock of a line." : "The words change each time the song comes round, once they have been sung");
	say(rhymes, "Which lines rhyme, four by four");
}

void SongDicePanel::show(const instrument::SongDice &dice, Shut now, bool hasRoom)
{
	for (auto *part : std::initializer_list<juce::Component *>{&verse, &tongue, &bols, &rhymes})
		part->setEnabled(now == Shut::Open || now == Shut::Lines);
	rhymes.setEnabled(rhymes.isEnabled() && !dice.bols); // strokes do not rhyme
	more.setEnabled(hasRoom && now != Shut::Notes);
	renew.setEnabled(now == Shut::Open || (now != Shut::Notes && dice.renews)); // what is on can still be turned off
	if ((std::exchange(shut, now) != now) | (std::exchange(room, hasRoom) != hasRoom))
	{
		explain();
		repaint();
	}
	if (dice == shown && sounds.isNotEmpty())
		return;
	shown = dice;
	rhymes.choose(static_cast<int>(dice.scheme), false);
	renew.setToggleState(dice.renews, juce::dontSendNotification);
	bols.setToggleState(dice.bols, juce::dontSendNotification);
	if (dice.bols)
	{
		sounds = "dha dhin na tin ta ge ka ti ra ki ta";
		habits = "What tabla players say, a stroke a note";
	}
	else if (dice.tongue == nullptr)
	{
		sounds = "For whoever has no words yet:";
		habits = "a tongue that nobody speaks";
	}
	else
	{
		const auto &t = *dice.tongue;
		sounds = signs(t.vowels, " ") + juce::String::fromUTF8("  \xc2\xb7  ");
		for (std::size_t i = 0; i < t.onsets.size(); ++i)
			sounds << (i > 0 ? " " : "") << signs(t.onsets[i]);
		habits = juce::String(PLACES[static_cast<int>(t.struck)]) + (t.agrees ? ", its vowels agree" : "") + (t.ends.empty() ? ", always open" : "");
	}
	repaint();
}

void SongDicePanel::resized()
{
	auto area = getLocalBounds().withTrimmedTop(TITLE);
	bols.setBounds(getLocalBounds().removeFromTop(TITLE).removeFromRight(RENEW).reduced(0, 2));
	auto row = area.removeFromTop(BUTTON);
	more.setBounds(row.removeFromRight(RENEW)); // over the other one of that width
	row.removeFromRight(GAP);
	verse.setBounds(row.removeFromLeft((row.getWidth() - GAP) / 2));
	tongue.setBounds(row.withTrimmedLeft(GAP));
	area.removeFromTop(GAP);
	row = area.removeFromTop(BUTTON);
	renew.setBounds(row.removeFromRight(RENEW));
	rhymes.setBounds(row.withTrimmedRight(GAP));
	area.removeFromTop(GAP);
	told = area.removeFromTop(TOLD);
}

void SongDicePanel::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.darkGrey));
	g.fillRect(getLocalBounds().removeFromTop(1));
	g.setColour(juce::Colour(p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Dice", getLocalBounds().removeFromTop(TITLE), juce::Justification::centredLeft);
	const bool open = shut == Shut::Open;
	g.setColour(juce::Colour(open ? p.mediumGrey : p.goldLight));
	g.setFont(juce::FontOptions(ui::Typography{}.sm));
	auto area = told;
	g.drawFittedText(open ? sounds : juce::String(REASONS[static_cast<int>(shut)][0]), area.removeFromTop(TOLD / 2), juce::Justification::centredLeft, 1, 0.7f);
	g.drawFittedText(open ? habits : juce::String(REASONS[static_cast<int>(shut)][1]), area, juce::Justification::centredLeft, 1, 0.7f);
}
