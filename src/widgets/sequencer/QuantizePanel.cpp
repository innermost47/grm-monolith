// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/QuantizePanel.h"
#include <iterator>
#include "models/window/ui.hpp"

using instrument::Quantize;

namespace
{
	constexpr double GRIDS[] = {0.0, 1.0, 0.5, 0.25, 0.125}; // quarter notes, 0: as played
	constexpr int WIDTH = 440, HEIGHT = 186, ROW = 34, KNOB = 92, KNOB_HEIGHT = 96, NOTE = 34, GAP = 11, LEVER_WIDTH = 40, LEVER = 21;

	juce::String division(double quarters) { return quarters > 0.0 ? "1/" + juce::String(juce::roundToInt(4.0 / quarters)) : juce::String("As played"); }
	juce::String percent(double share) { return juce::String(juce::roundToInt(100.0 * share)) + " %"; }

	juce::StringArray names()
	{
		juce::StringArray all;
		for (const double g : GRIDS)
			all.add(division(g));
		return all;
	}
}

juce::String QuantizePanel::nameOf(const Quantize &q)
{
	const auto name = division(q.grid) + (q.on() && q.triplets ? " T" : "");
	return q.on() && q.strength < 1.0f ? name + ", " + percent(q.strength) : name;
}

QuantizePanel::QuantizePanel(PhraseSheet &of)
	: sheet(of), grid("Quantize grid", names()), strength("Strength", {0.0, 1.0, 0.01}, 1.0, percent),
	  swing("Swing", {Quantize::STRAIGHT, Quantize::LONGEST_SWING, 0.01}, Quantize::STRAIGHT, percent),
	  triplets(juce::Colour(ui::palette().gold)), ends(juce::Colour(ui::palette().gold))
{
	setName("Quantize panel");
	grid.setLit(juce::Colour(ui::palette().gold), juce::Colour(ui::palette().obsidian));
	grid.onChoose = [this](int index) { change([index](Quantize &q) { q.grid = GRIDS[index]; }); };
	strength.setHelp("How far each note goes towards the grid. What is left is the time of the hand.");
	strength.onTurn = [this](double v) { change([v](Quantize &q) { q.strength = static_cast<float>(v); }); };
	swing.setHelp("Of each pair of divisions, the share of the first one. 50 % is straight, 67 % rolls as triplets do.");
	swing.onTurn = [this](double v) { change([v](Quantize &q) { q.swing = static_cast<float>(v); }); };
	for (auto *knob : {&strength, &swing})
	{
		knob->onGrab = [this] { sheet.begin(); };
		knob->onRelease = [this] { sheet.end(); };
		addAndMakeVisible(knob);
	}
	prepare(triplets, "Triplets", "Three divisions in the time of two.", &Quantize::triplets);
	prepare(ends, "Ends too", "The notes stop on the grid as well. Off, their ends follow their starts, and what slid still slides.", &Quantize::ends);
	addAndMakeVisible(grid);
	setSize(WIDTH, HEIGHT);
	refresh();
}

void QuantizePanel::prepare(AnalogSwitch &lever, const juce::String &name, const juce::String &help, bool Quantize::*what)
{
	lever.setName(name);
	lever.setTitle(name);
	lever.setTooltip(help);
	lever.onClick = [this, &lever, what] { change([&lever, what](Quantize &q) { q.*what = lever.getToggleState(); }); };
	addAndMakeVisible(lever);
}

void QuantizePanel::change(const std::function<void(Quantize &)> &how)
{
	auto now = sheet.drawn().quantize;
	how(now);
	if (now != sheet.drawn().quantize)
		sheet.quantize(now);
}

void QuantizePanel::refresh()
{
	const auto &now = sheet.drawn().quantize;
	for (int i = 0; i < static_cast<int>(std::size(GRIDS)); ++i)
		if (GRIDS[i] == now.grid && grid.getChosen() != i)
			grid.choose(i, false);
	strength.show(now.strength);
	swing.show(now.swing);
	triplets.setToggleState(now.triplets, juce::dontSendNotification);
	ends.setToggleState(now.ends, juce::dontSendNotification);
	for (auto *part : std::initializer_list<juce::Component *>{&strength, &triplets, &ends})
		part->setEnabled(now.on());
	swing.setEnabled(now.on() && !now.triplets);
	repaint();
}

void QuantizePanel::paint(juce::Graphics &g)
{
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(ui::palette().warmWhite).withMultipliedAlpha(triplets.isEnabled() ? 1.0f : 0.35f));
	g.drawText(triplets.getName(), tripletsName, juce::Justification::centredLeft);
	g.drawText(ends.getName(), endsName, juce::Justification::centredLeft);
	g.setColour(juce::Colour(ui::palette().mediumGrey));
	g.setFont(juce::FontOptions(ui::Typography{}.info));
	g.drawFittedText("The time of the hand is kept: As played gives it back. Once on the grid, a note moved by the mouse stays where it is put.", note, juce::Justification::centredLeft, 2, 1.0f);
}

void QuantizePanel::resized()
{
	auto area = getLocalBounds();
	grid.setBounds(area.removeFromTop(ROW));
	area.removeFromTop(GAP);
	note = area.removeFromBottom(NOTE);
	area.removeFromBottom(GAP);
	area = area.removeFromTop(KNOB_HEIGHT);
	strength.setBounds(area.removeFromLeft(KNOB));
	area.removeFromLeft(GAP);
	swing.setBounds(area.removeFromLeft(KNOB));
	area.removeFromLeft(3 * GAP);
	const auto place = [&area](AnalogSwitch &lever, juce::Rectangle<int> &name, int y)
	{
		const juce::Rectangle<int> row(area.getX(), y - ROW / 2, area.getWidth(), ROW);
		lever.setBounds(row.withWidth(LEVER_WIDTH).withSizeKeepingCentre(LEVER_WIDTH, LEVER));
		name = row.withTrimmedLeft(LEVER_WIDTH + GAP);
	};
	place(triplets, tripletsName, area.getY() + area.getHeight() / 4 + 4);
	place(ends, endsName, area.getBottom() - area.getHeight() / 4 - 4);
}
