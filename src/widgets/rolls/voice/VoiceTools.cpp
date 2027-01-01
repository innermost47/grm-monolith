// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/voice/VoiceTools.h"
#include <initializer_list>
#include <iterator>
#include <numeric>
#include "models/window/ui.hpp"

namespace { constexpr int WIDTHS[] = {48, 66, 118, 102, 146}, SHORT[] = {42, 58, 50, 54, 76}, INSET = 1, GROUP = 10; } // px

VoiceTools::VoiceTools(UiContext &context) : ui(context), keys(context)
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
	addAndMakeVisible(keys);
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

void VoiceTools::refresh(bool voice, bool locked, int track)
{
	setVisible(voice);
	keys.follow(track);
	if (!voice || locked)
		for (auto *brush : {&line, &vibrato})
			brush->setToggleState(false, juce::dontSendNotification);
	for (auto *writes : {&line, &vibrato, &words})
		writes->setEnabled(!locked);
	mouth.setToggleState(ui.view.mouthShown.load(), juce::dontSendNotification);
}

VoiceTools::Brush VoiceTools::brush() const { return !isVisible() ? Brush::None : line.getToggleState() ? Brush::Line : vibrato.getToggleState() ? Brush::Vibrato : Brush::None; }

int VoiceTools::width() { return std::accumulate(std::begin(WIDTHS), std::end(WIDTHS), 3 * GROUP); }

// In a narrow window, each of them says less rather than going out of sight.
void VoiceTools::resized()
{
	auto area = getLocalBounds().reduced(0, INSET);
	const bool whole = area.getWidth() >= width();
	words.setButtonText(whole ? "Write the words" : "Write");
	mouth.setButtonText(whole ? "Mouth, words" : "Mouth");
	keys.fit(whole);
	const auto &widths = whole ? WIDTHS : SHORT;
	const int group = whole ? GROUP : 2, asked = std::accumulate(std::begin(widths), std::end(widths), 3 * group);
	const double share = juce::jmin(1.0, area.getWidth() / static_cast<double>(asked));
	double x = area.getX();
	int i = 0;
	for (auto *button : std::initializer_list<juce::Button *>{&line, &vibrato, &words, &mouth, &keys})
	{
		const double wide = widths[i] * share;
		button->setBounds(area.withX(juce::roundToInt(x)).withWidth(juce::roundToInt(wide)).reduced(INSET, 0));
		x += wide + (i > 0 ? group * share : 0.0);
		++i;
	}
}
