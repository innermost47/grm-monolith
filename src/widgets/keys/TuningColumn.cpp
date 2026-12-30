// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/TuningColumn.h"
#include "models/window/ui.hpp"

namespace { constexpr int HEADER = 34, GAP = 6; }

TuningColumn::TuningColumn(UiContext &context) : ui(context), letters(context, ModuleTabs::Size::Letters)
{
	setName("Tuning");
	addAndMakeVisible(letters);
	showScale();
	ui.frames.add(this);
}

TuningColumn::~TuningColumn() { ui.frames.remove(this); }

void TuningColumn::frame(double)
{
	if (ui.view.module.load() != shown)
		showScale();
}

void TuningColumn::showScale()
{
	shown = ui.view.module.load();
	scale = std::make_unique<TuningScale>(ui, shown);
	addAndMakeVisible(*scale);
	resized();
}

void TuningColumn::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Tuning", getLocalBounds().withHeight(HEADER), juce::Justification::centred);
}

void TuningColumn::resized()
{
	auto area = getLocalBounds().withTrimmedTop(HEADER).reduced(6, 0).withTrimmedBottom(6);
	letters.setBounds(area.removeFromTop(letters.preferredHeight()));
	area.removeFromTop(GAP);
	scale->setBounds(area);
}
