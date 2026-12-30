// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/MidiRouteChoice.h"
#include "PluginProcessor.h"
#include "core/midi/MidiRouteConstants.hpp"
#include "core/modules/ParameterRegistry.h"

namespace
{
	constexpr int GAP = 8;
	constexpr float CONTROLLERS = 0.56f; // of the width
}

MidiRouteChoice::MidiRouteChoice(UiContext &context, int m)
	: controllers(context.processor.standalone() != nullptr ? std::make_unique<ControllerMenu>(context, m) : nullptr),
	  channel(context, juce::String(instrument::ParameterRegistry::modulePrefix(m)) + instrument::midiroute::CHANNEL_ID, ui::moduleColour(m))
{
	channel.getPill().setTooltip("The MIDI channel that plays " + juce::String(instrument::MODULE_NAMES[m]));
	addAndMakeVisible(channel);
	if (controllers != nullptr)
		addAndMakeVisible(*controllers);
}

void MidiRouteChoice::resized()
{
	auto area = getLocalBounds();
	if (controllers != nullptr)
	{
		controllers->setBounds(area.removeFromLeft(juce::roundToInt(CONTROLLERS * static_cast<float>(area.getWidth()))));
		area.removeFromLeft(GAP);
	}
	channel.setBounds(area);
}
