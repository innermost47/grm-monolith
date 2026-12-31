// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/VoiceTools.h"
#include "models/window/ui.hpp"

namespace { constexpr int WIDTHS[] = {48, 66, 118, 102}, INSET = 1, GROUP = 10; } // px

VoiceTools::VoiceTools(UiContext &context) : ui(context)
{
	setName("Voice tools");
	const auto &palette = ui::palette();
	for (auto *button : {&line, &vibrato, &words, &mouth})
	{
		button->setName(button->getButtonText());
		button->setMouseClickGrabsKeyboardFocus(false);
		button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(button == &mouth ? palette.warmWhite : palette.goldLight));
		button->setColour(juce::TextButton::textColourOnId, juce::Colour(palette.obsidian));
		addAndMakeVisible(button);
	}
	line.setTooltip("Drag over the notes: the voice goes where the hand goes. A double click makes a note straight again.");
	vibrato.setTooltip("Drag over a note: the voice swings there. Up and down sets how wide. A double click takes it away.");
	words.setTooltip("Writes a syllable on each note, from the one that is chosen (Enter)");
	mouth.setTooltip("Beside the notes: the mouth and the sounds of a syllable, or the words of the song");
	line.onClick = [this] { choose(line); };
	vibrato.onClick = [this] { choose(vibrato); };
	words.onClick = [this] { if (onWrite) onWrite(); };
	mouth.onClick = [this]
	{
		ui.view.mouthShown.store(!ui.view.mouthShown.load());
		if (onMouth)
			onMouth();
	};
}

void VoiceTools::choose(juce::TextButton &wanted)
{
	const bool on = !wanted.getToggleState();
	line.setToggleState(on && &wanted == &line, juce::dontSendNotification);
	vibrato.setToggleState(on && &wanted == &vibrato, juce::dontSendNotification);
}

void VoiceTools::refresh(bool voice, bool locked)
{
	setVisible(voice);
	if (!voice || locked)
		for (auto *brush : {&line, &vibrato})
			brush->setToggleState(false, juce::dontSendNotification);
	for (auto *writes : {&line, &vibrato, &words})
		writes->setEnabled(!locked);
	mouth.setToggleState(ui.view.mouthShown.load(), juce::dontSendNotification);
}

VoiceTools::Brush VoiceTools::brush() const { return !isVisible() ? Brush::None : line.getToggleState() ? Brush::Line : vibrato.getToggleState() ? Brush::Vibrato : Brush::None; }

int VoiceTools::width() { return WIDTHS[0] + WIDTHS[1] + WIDTHS[2] + WIDTHS[3] + 2 * GROUP; }

void VoiceTools::resized()
{
	auto area = getLocalBounds().reduced(0, INSET);
	int i = 0;
	for (auto *button : {&line, &vibrato, &words, &mouth})
	{
		button->setBounds(area.removeFromLeft(WIDTHS[i]).reduced(INSET, 0));
		if (i == 1 || i == 2)
			area.removeFromLeft(GROUP);
		++i;
	}
}
