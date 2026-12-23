// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MixerDock.h"

MixerDock::MixerDock(UiContext &context) : DockedPanel("Mixer dock", context.view.mixer), ui(context)
{
	for (int strip = 0; strip <= instrument::mixer::CHANNELS; ++strip)
	{
		strips.push_back(std::make_unique<MixerStrip>(context, instrument::MixerChannel::at(strip)));
		addAndMakeVisible(*strips.back());
	}
}

void MixerDock::paint(juce::Graphics &g) { ui::drawPanelFrame(g, getLocalBounds().toFloat()); }

void MixerDock::resized()
{
	const auto area = getLocalBounds().reduced(8);
	const int count = static_cast<int>(strips.size());
	for (int i = 0; i < count; ++i)
		strips[static_cast<std::size_t>(i)]->setBounds(juce::Rectangle<int>::leftTopRightBottom(area.getX() + area.getWidth() * i / count, area.getY(),
																								area.getX() + area.getWidth() * (i + 1) / count, area.getBottom()).reduced(2, 0));
}
