// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mix/MixerDock.h"
#include "PluginProcessor.h"

namespace
{
	constexpr int WIDTHS = 17, GAP = 2; // so many strips would fill the panel; px on each side of one
}

MixerDock::MixerDock(UiContext &context) : DockedPanel("Mixer dock", context.view.mixer), ui(context), detail(context), master(context)
{
	for (int strip = 0; strip <= instrument::mixer::CHANNELS; ++strip)
	{
		strips.push_back(std::make_unique<MixerStrip>(context, instrument::MixerChannel::at(strip)));
		addAndMakeVisible(*strips.back());
	}
	addChildComponent(detail);
	addChildComponent(master);
	showChosen();
	ui.frames.add(this);
}

MixerDock::~MixerDock()
{
	ui.processor.showMeters(false);
	ui.frames.remove(this);
}

void MixerDock::showChosen()
{
	mastered = ui.view.showsMaster();
	detail.setVisible(!mastered);
	master.setVisible(mastered);
}

// Wherever a module is chosen, its strip is lit.
void MixerDock::frame(double)
{
	ui.processor.showMeters(isShowing());
	const bool turned = mastered != ui.view.showsMaster();
	if (turned)
		showChosen();
	if (isShowing() && (ui.processor.inputNames().changed(labels) || std::exchange(chosen, ui.view.mixPlace()) != ui.view.mixPlace() || turned))
		repaint();
}

void MixerDock::paint(juce::Graphics &g) { ui::drawPanelFrame(g, getLocalBounds().toFloat()); }

void MixerDock::resized()
{
	auto area = getLocalBounds().reduced(8);
	const int width = area.getWidth() / WIDTHS;
	strips.back()->setBounds(area.removeFromRight(width).reduced(GAP, 0));
	for (std::size_t i = 0; i < instrument::place::COUNT; ++i)
		strips[i]->setBounds(area.removeFromLeft(width).reduced(GAP, 0));
	detail.setBounds(area.reduced(GAP + 2, 0));
	master.setBounds(detail.getBounds());
}
