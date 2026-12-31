// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/rolls/FluteTools.h"
#include "models/window/ui.hpp"

namespace { constexpr int WIDTHS[] = {58, 66, 92}, INSET = 1, GROUP = 10; } // px

FluteTools::FluteTools(UiContext &context) : ui(context)
{
	setName("Flute tools");
	const auto &palette = ui::palette();
	for (auto *button : {&climb, &vibrato, &octave})
	{
		button->setName(button->getButtonText());
		button->setMouseClickGrabsKeyboardFocus(false);
		button->setColour(juce::TextButton::buttonOnColourId, juce::Colour(palette.goldLight));
		button->setColour(juce::TextButton::textColourOnId, juce::Colour(palette.obsidian));
		addAndMakeVisible(button);
	}
	climb.setTooltip("Drag over a note, or click it: the breath makes it leap to the next stage of the pipe there, on the same fingers. Written in Blowing.");
	vibrato.setTooltip("Drag over a note: the breath swings there. Up and down sets how deep. Written in Blowing.");
	climb.onClick = [this] { choose(climb); };
	vibrato.onClick = [this] { choose(vibrato); };
	octave.onClick = [this]
	{
		ui.view.oneOctave.store(!ui.view.oneOctave.load());
		if (onFold)
			onFold();
	};
}

void FluteTools::choose(juce::TextButton &wanted)
{
	const bool on = !wanted.getToggleState();
	climb.setToggleState(on && &wanted == &climb, juce::dontSendNotification);
	vibrato.setToggleState(on && &wanted == &vibrato, juce::dontSendNotification);
}

void FluteTools::refresh(bool flute, const instrument::FluteFingers &fingers, bool locked)
{
	setVisible(flute && fingers.there);
	if (!isVisible() || locked)
		for (auto *brush : {&climb, &vibrato})
			brush->setToggleState(false, juce::dontSendNotification);
	climb.setEnabled(!locked);
	vibrato.setEnabled(!locked);
	holes = fingers.holes;
	octave.setVisible(holes);
	octave.setButtonText(fingers.stopped ? "One twelfth" : "One octave");
	octave.setTooltip(fingers.stopped ? "The notes where the fingers are, on one twelfth: a dot counts each twelfth the breath adds. Off, where they sound."
									  : "The notes where the fingers are, on one octave: a dot counts each octave the breath adds. Off, where they sound.");
	octave.setToggleState(ui.view.oneOctave.load(), juce::dontSendNotification);
}

FluteTools::Brush FluteTools::brush() const { return !isVisible() ? Brush::None : climb.getToggleState() ? Brush::Climb : vibrato.getToggleState() ? Brush::Vibrato : Brush::None; }

bool FluteTools::folds() const { return isVisible() && holes && ui.view.oneOctave.load(); }

int FluteTools::width() const { return WIDTHS[0] + WIDTHS[1] + GROUP + (holes ? WIDTHS[2] : 0); }

void FluteTools::resized()
{
	auto area = getLocalBounds().reduced(0, INSET);
	climb.setBounds(area.removeFromLeft(WIDTHS[0]).reduced(INSET, 0));
	vibrato.setBounds(area.removeFromLeft(WIDTHS[1]).reduced(INSET, 0));
	area.removeFromLeft(GROUP);
	octave.setBounds(area.removeFromLeft(WIDTHS[2]).reduced(INSET, 0));
}
