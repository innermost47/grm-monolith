// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackOff.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "style/TextWidth.h"
#include "widgets/mapping/MappingNames.h"

namespace { constexpr int SWITCH = 44, HIGH = 24, GAP = 12; } // px

TrackOff::TrackOff(UiContext &context, int m)
	: ui(context), module(m), words(juce::String(instrument::MODULE_NAMES[m]) + " is off"), power(context.state, instrument::ParameterRegistry::modulePrefix(m), ui::moduleColour(m))
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "off");
	power.setTooltip("Switch this module on, and choose what plays it");
	power.addMouseListener(this, false);
	ui.spots.add(power, MappingNames::knob(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "power"));
	addAndMakeVisible(power);
}

bool TrackOff::isDue(const UiContext &ui, int track)
{
	const auto &data = ui.processor.getSequencerData();
	return ui.modules.of(track).bodyOff() && !data.isEdited(data.shown(track));
}

int TrackOff::wordsWidth() const { return juce::roundToInt(ui::textWidth(juce::FontOptions(ui::Typography{}.regular), words)) + 2; }

juce::Rectangle<int> TrackOff::line() const { return getLocalBounds().withSizeKeepingCentre(juce::jmin(getWidth(), wordsWidth() + GAP + SWITCH), HIGH); }

void TrackOff::resized() { power.setBounds(line().removeFromRight(SWITCH)); }

void TrackOff::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(words, line().withTrimmedRight(SWITCH + GAP), juce::Justification::centredLeft);
}

void TrackOff::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && e.eventComponent == &power && ui.learn)
		ui.learn(power.getName(), &power);
}
