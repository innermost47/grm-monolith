// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/KeyRangeSettings.h"
#include "core/midi/KeyRangeConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int CAPTION = 18, GAP = 6;
	juce::String idOf(int module, const char *suffix) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)) + suffix; }
}

KeyRangeSettings::KeyRangeSettings(UiContext &context, int module)
	: low(context, idOf(module, instrument::keyrange::LOW_ID), ui::moduleColour(module)), high(context, idOf(module, instrument::keyrange::HIGH_ID), ui::moduleColour(module)),
	  octave(context, idOf(module, instrument::keyrange::OCTAVE_ID), ui::moduleColour(module))
{
	setName("Key range");
	low.setPitches(instrument::MIDI_NOTE_MIN);
	high.setPitches(instrument::MIDI_NOTE_MIN);
	low.getPill().setTooltip("First key that plays this module");
	high.getPill().setTooltip("Last key that plays this module");
	octave.getPill().setTooltip("Octave the keys sound on a module that follows the notes");
	for (auto *part : {&low, &high, &octave})
		addAndMakeVisible(part);
}

void KeyRangeSettings::paint(juce::Graphics &g)
{
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	for (const auto &[text, part] : {std::pair<const char *, const juce::Component *>{"From", &low}, {"To", &high}, {"Octave", &octave}})
		g.drawText(text, part->getBounds().withY(0).withHeight(CAPTION), juce::Justification::centredLeft);
}

void KeyRangeSettings::resized()
{
	auto area = getLocalBounds().withTrimmedTop(CAPTION);
	const int width = (area.getWidth() - 2 * GAP) / 3;
	low.setBounds(area.removeFromLeft(width));
	area.removeFromLeft(GAP);
	high.setBounds(area.removeFromLeft(width));
	area.removeFromLeft(GAP);
	octave.setBounds(area);
}
