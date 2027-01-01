// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/keys/tuning/TuningColumn.h"
#include "models/window/ui.hpp"
#include "widgets/keys/tuning/TuningEvery.h"
#include "widgets/keys/tuning/TuningScale.h"

namespace { constexpr int HEADER = 34, GAP = 6, ALL = 26, EVERY = TuningMenu::EVERY; }

TuningColumn::TuningColumn(UiContext &context) : ui(context), letters(context, ModuleTabs::Size::Letters)
{
	setName("Tuning");
	letters.onPick = [this]
	{
		ui.view.tuneAll.store(false);
		frame(0.0);
	};
	addAndMakeVisible(letters);
	every.setTooltip("Every module at once: the scale, the tonic and the notes that are changed here go to the four of them. A letter comes back to one.");
	every.setColour(juce::TextButton::buttonOnColourId, juce::Colour(ui::palette().gold));
	every.setColour(juce::TextButton::textColourOnId, juce::Colour(ui::palette().obsidian));
	every.onClick = [this]
	{
		ui.view.tuneAll.store(true);
		frame(0.0);
	};
	addAndMakeVisible(every);
	showScale();
	ui.frames.add(this);
}

TuningColumn::~TuningColumn() { ui.frames.remove(this); }

void TuningColumn::frame(double)
{
	if ((ui.view.tuneAll.load() ? EVERY : ui.view.module.load()) != shown)
		showScale();
}

void TuningColumn::showScale()
{
	const bool all = ui.view.tuneAll.load();
	shown = all ? EVERY : ui.view.module.load();
	letters.setLit(!all);
	every.setToggleState(all, juce::dontSendNotification);
	scale.reset(); // a knob still in the hand is let go before another takes its place
	if (all)
		scale = std::make_unique<TuningEvery>(ui);
	else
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
	every.setBounds(area.removeFromTop(ALL).reduced(2, 1));
	area.removeFromTop(GAP);
	if (scale != nullptr)
		scale->setBounds(area);
}
