// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/knobs/ValueKnob.h"
#include "models/window/ui.hpp"

ValueKnob::ValueKnob(const juce::String &name, juce::NormalisableRange<double> range, double rest, std::function<juce::String(double)> text) : juce::Component(name)
{
	dial.setName(name);
	dial.setTitle(name);
	dial.setNormalisableRange(range);
	dial.setDoubleClickReturnValue(true, rest);
	dial.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(ui::palette().gold));
	dial.textFromValueFunction = std::move(text);
	dial.setValue(rest, juce::dontSendNotification);
	dial.onDragStart = [this] { if (onGrab) onGrab(); };
	dial.onDragEnd = [this] { if (onRelease) onRelease(); };
	dial.onValueChange = [this]
	{
		repaint();
		if (onTurn)
			onTurn(dial.getValue());
	};
	addAndMakeVisible(dial);
}

void ValueKnob::show(double value)
{
	dial.setValue(value, juce::dontSendNotification);
	repaint();
}

void ValueKnob::paint(juce::Graphics &g)
{
	const float faint = isEnabled() ? 1.0f : 0.35f;
	auto lines = getLocalBounds().removeFromBottom(2 * LINE);
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(ui::palette().warmWhite).withMultipliedAlpha(faint));
	g.drawFittedText(getName(), lines.removeFromTop(LINE), juce::Justification::centred, 1, 0.7f);
	g.setColour(juce::Colour(ui::palette().mediumGrey).withMultipliedAlpha(faint));
	g.drawFittedText(dial.getTextFromValue(dial.getValue()), lines, juce::Justification::centred, 1, 0.7f);
}

void ValueKnob::resized() { dial.setBounds(getLocalBounds().withTrimmedBottom(2 * LINE)); }
