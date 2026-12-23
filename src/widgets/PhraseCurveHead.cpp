// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PhraseCurveHead.h"
#include "../models/ChoiceIconSet.hpp"
#include "../models/ui.hpp"
#include "../style/IconLibrary.h"

namespace { constexpr int ICON = 16, BUTTON_ROW = 22, ROOMY = 40; }

PhraseCurveHead::PhraseCurveHead() : reset(ui::IconId::eraser, "Reset: forget this curve and give the knob back")
{
	shapes.setName("Curve shapes");
	reset.setName("Curve reset");
	shapes.setTooltip("Flat, reset, and ready-made movements, in the selection or in the whole phrase");
	shapes.onClick = [this] { if (onShapes) onShapes(); };
	reset.onClick = [this] { if (onReset) onReset(); };
	addAndMakeVisible(shapes);
	addAndMakeVisible(reset);
}

void PhraseCurveHead::show(const instrument::ControlView &view, juce::Colour ink, bool written, bool isFront)
{
	control = view;
	colour = ink;
	front = isFront;
	reset.setEnabled(written);
	repaint();
}

void PhraseCurveHead::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoal));
	g.fillRect(getLocalBounds().withTrimmedTop(1));
	if (front)
	{
		g.setColour(colour);
		g.fillRect(getLocalBounds().withTrimmedTop(1).removeFromLeft(3));
	}
	auto row = getLocalBounds().withTrimmedLeft(8).withTrimmedRight(2);
	if (getHeight() >= ROOMY)
		row = row.removeFromTop(getHeight() - BUTTON_ROW - 2);
	else
		row.removeFromRight(getWidth() / 2 - 6);
	const auto ink = juce::Colour(control.heard ? p.warmWhite : p.mediumGrey);
	IconLibrary::getInstance().draw(g, ui::targetIcon(control.meaning), row.removeFromLeft(ICON).withSizeKeepingCentre(ICON, ICON).toFloat(), ink);
	row.removeFromLeft(5);
	g.setColour(ink);
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawFittedText(control.label, row, juce::Justification::centredLeft, 1, 0.65f);
}

void PhraseCurveHead::resized()
{
	auto area = getLocalBounds().reduced(4, 0);
	auto row = getHeight() >= ROOMY ? area.removeFromBottom(BUTTON_ROW + 2).withTrimmedBottom(2) : area.removeFromRight(area.getWidth() / 2).withSizeKeepingCentre(area.getWidth() / 2, juce::jmin(BUTTON_ROW, getHeight() - 2));
	reset.setBounds(row.removeFromRight(BUTTON_ROW));
	row.removeFromRight(3);
	shapes.setBounds(row);
}
