// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"

// "──── LABEL ────": a section title across the panel, in the manner of vintage analog synth front panels.
class SectionDivider : public juce::Component
{
public:
	SectionDivider(const juce::String &label, juce::Colour accent) : text(label), colour(accent) {}

	void paint(juce::Graphics &g) override
	{
		const auto bounds = getLocalBounds().toFloat();
		const juce::Font font(juce::FontOptions(9.5f, juce::Font::bold));
		const float textWidth = juce::GlyphArrangement::getStringWidth(font, text) + 12.0f;
		const float midY = bounds.getCentreY();
		const float lineLength = (bounds.getWidth() - textWidth) * 0.5f;

		g.setColour(colour.withAlpha(0.45f));
		g.drawLine(bounds.getX(), midY, bounds.getX() + lineLength, midY, 1.0f);
		g.drawLine(bounds.getRight() - lineLength, midY, bounds.getRight(), midY, 1.0f);

		g.setColour(colour);
		g.setFont(font);
		g.drawText(text, bounds.withSizeKeepingCentre(textWidth, bounds.getHeight()), juce::Justification::centred);
	}

private:
	juce::String text;
	juce::Colour colour;
};
