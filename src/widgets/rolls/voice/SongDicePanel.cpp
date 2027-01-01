// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/SongDicePanel.h"
#include "core/player/speech/SpokenSounds.h"
#include "models/window/ui.hpp"

using instrument::RhymeScheme;
using instrument::SpokenSounds;
using instrument::Tongue;

namespace
{
	constexpr int TITLE = 24, BUTTON = 26, GAP = 6, TOLD = 28, RENEW = 104; // px
	constexpr const char *PLACES[] = {"Struck on the first", "Struck on the second", "Struck on the third from the end", "Struck before the last", "Struck on the last", "Struck where each word wants"};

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
	verse.setTooltip("Other words, in the same tongue. The lines that are locked stay, and are still answered.");
	tongue.setTooltip("Another tongue, that nobody speaks: its sounds, its syllables, its words. And a verse said in it.");
	renew.setName("New words each turn");
	renew.setTooltip("The words change each time the song comes round, once they have been sung");
	verse.onClick = [this] { onVerse(); };
	tongue.onClick = [this] { onTongue(); };
	renew.onClick = [this] { onRenew(!shown.renews); };
	renew.setColour(juce::TextButton::buttonOnColourId, juce::Colour(p.goldLight));
	renew.setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
	rhymes.setTooltip("Which lines rhyme, four by four");
	rhymes.setLit(ink, juce::Colour(p.obsidian));
	rhymes.onChoose = [this](int one) { onScheme(static_cast<RhymeScheme>(one)); };
	for (auto *button : {&verse, &tongue, &renew})
	{
		button->setMouseClickGrabsKeyboardFocus(false);
		addAndMakeVisible(button);
	}
	addAndMakeVisible(rhymes);
	show({}, false);
}

void SongDicePanel::show(const instrument::SongDice &dice, bool locked)
{
	for (auto *part : std::initializer_list<juce::Component *>{&verse, &tongue, &rhymes})
		part->setEnabled(!locked);
	renew.setEnabled(!locked);
	if (dice == shown && sounds.isNotEmpty())
		return;
	shown = dice;
	rhymes.choose(static_cast<int>(dice.scheme), false);
	renew.setToggleState(dice.renews, juce::dontSendNotification);
	if (dice.tongue == nullptr)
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
	auto row = area.removeFromTop(BUTTON);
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
	g.setColour(juce::Colour(p.mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.sm));
	auto area = told;
	g.drawFittedText(sounds, area.removeFromTop(TOLD / 2), juce::Justification::centredLeft, 1, 0.7f);
	g.drawText(habits, area, juce::Justification::centredLeft, true);
}
