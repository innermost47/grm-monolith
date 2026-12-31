// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/VoicePanel.h"
#include "models/window/ui.hpp"

namespace { constexpr int PAD = 10, GAP = 6, HEAD = 24, TAB = 60, FOLLOW = 62; } // px

VoicePanel::VoicePanel(UiContext &context, PhraseSheet &sheet) : ui(context), singer(context), song(context, sheet)
{
	setName("Voice panel");
	const auto &p = ui::palette();
	for (auto *button : {&faces, &page, &follow})
	{
		button->setMouseClickGrabsKeyboardFocus(false);
		button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(button == &follow ? p.warmWhite : p.goldLight));
		button->setColour(juce::TextButton::textColourOnId, juce::Colour(p.obsidian));
		addAndMakeVisible(button);
	}
	faces.setName("Mouth page");
	page.setName("Words page");
	follow.setName("Follow the singer");
	faces.setTooltip("The mouth, and the sounds of a syllable");
	page.setTooltip("The words of the song, to read and to write");
	follow.setTooltip("While it plays, this panel follows the singer. Off, it stays on what is chosen.");
	faces.onClick = [this] { turn(false); };
	page.onClick = [this] { turn(true); };
	follow.onClick = [this]
	{
		ui.view.mouthFollows.store(!ui.view.mouthFollows.load());
		follow.setToggleState(ui.view.mouthFollows.load(), juce::dontSendNotification);
	};
	addChildComponent(singer);
	addChildComponent(song);
}

void VoicePanel::turn(bool toWords) { ui.view.wordsShown.store(toWords); }

void VoicePanel::setModule(int module)
{
	singer.setModule(module);
	song.setModule(module);
}

void VoicePanel::advance(double elapsed, bool playing, const instrument::SungWord *sung)
{
	const bool words = ui.view.wordsShown.load();
	faces.setToggleState(!words, juce::dontSendNotification);
	page.setToggleState(words, juce::dontSendNotification);
	follow.setToggleState(ui.view.mouthFollows.load(), juce::dontSendNotification);
	song.setVisible(words);
	singer.setVisible(!words);
	if (words)
		song.advance(playing);
	else
		singer.advance(elapsed, playing, sung);
}

void VoicePanel::resized()
{
	auto area = getLocalBounds().reduced(PAD, GAP);
	auto head = area.removeFromTop(HEAD);
	follow.setBounds(head.removeFromRight(FOLLOW));
	faces.setBounds(head.removeFromLeft(TAB));
	page.setBounds(head.removeFromLeft(TAB + 2).withTrimmedLeft(2));
	area.removeFromTop(GAP);
	singer.setBounds(area);
	song.setBounds(area);
}

void VoicePanel::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
}
