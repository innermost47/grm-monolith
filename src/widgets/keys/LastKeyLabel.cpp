// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/LastKeyLabel.h"
#include "PluginProcessor.h"
#include "core/tuning/Tuning.h"
#include "models/window/ui.hpp"

LastKeyLabel::LastKeyLabel(UiContext &context) : ui(context), shown(getText())
{
	setName("Last key");
	ui.frames.add(this);
}

LastKeyLabel::~LastKeyLabel() { ui.frames.remove(this); }

juce::String LastKeyLabel::getText() const
{
	const auto &routes = ui.processor.midiRoutes();
	const auto key = routes.lastKey();
	if (key.source < 0)
		return "None yet. The channel of the next key or pad the artist plays shows here.";
	return routes.nameOf(key.source) + ", channel " + juce::String(key.channel) + ", " + juce::String(instrument::Tuning::noteName(key.note));
}

void LastKeyLabel::frame(double)
{
	if (auto now = getText(); now != shown)
	{
		shown = std::move(now);
		repaint();
	}
}

void LastKeyLabel::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(16.0f));
	g.drawFittedText(shown, getLocalBounds(), juce::Justification::centredLeft, 1, 0.75f);
}
