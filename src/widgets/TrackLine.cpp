// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TrackLine.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "../style/IconLibrary.h"
#include "../style/TextWidth.h"
#include "TrackHead.hpp"

namespace
{
	constexpr int CARET = 12, GAP = 5, MOST_BUTTON = 24, MOST_DIAL = 34, PAD = 8; // px
	constexpr float CORNER = 10.0f;
	juce::Font nameFont() { return juce::FontOptions(ui::Typography{}.regular, juce::Font::bold); }
}

TrackLine::TrackLine(UiContext &context, int m, instrument::SequenceClipboard &copied) : ui(context), module(m), switches(context, m), patterns(context, m, copied), glance(context, m), dial(ui::moduleColour(m)), ribbons(context, m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "line");
	setMouseCursor(juce::MouseCursor::PointingHandCursor);
	addAndMakeVisible(switches);
	addAndMakeVisible(patterns);
	addAndMakeVisible(glance);
	dial.setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "line_dial");
	dial.setInterceptsMouseClicks(false, false); // a click opens the track, there as elsewhere
	addAndMakeVisible(dial);
	addChildComponent(ribbons);
	ui.frames.add(this);
	refresh();
}

TrackLine::~TrackLine() { ui.frames.remove(this); }

void TrackLine::refresh()
{
	shown = ui.modules.version();
	itself = ui.modules.of(module).playsItself();
	glance.setVisible(!itself);
	dial.setVisible(!itself);
	patterns.setVisible(!itself); // its cycle is not in them
	ribbons.setVisible(itself);
	setTooltip("Open the track of " + juce::String(instrument::MODULE_NAMES[module]) + ": " + ui.modules.saidOf(module));
	repaint();
}

void TrackLine::frame(double)
{
	if (isShowing() && (shown != ui.modules.version() || itself != ui.modules.of(module).playsItself()))
		refresh();
	if (dial.isVisible())
		dial.show(glance.face());
}

void TrackLine::resized()
{
	auto area = getLocalBounds();
	auto head = area.removeFromLeft(trackHead::WIDTH);
	const int side = juce::jmin(MOST_BUTTON, getHeight() - 6);
	const auto turning = area.removeFromRight(trackHead::LOOP);
	dial.setBounds(turning.withSizeKeepingCentre(juce::jmin(MOST_DIAL, getHeight()), juce::jmin(MOST_DIAL, getHeight())));
	switches.setBounds(head.removeFromRight(TrackSwitches::widthFor(side)).withSizeKeepingCentre(TrackSwitches::widthFor(side), side));
	ribbons.setBounds(area.withRight(getWidth() - PAD).reduced(0, 3));
	patterns.setBounds(area.removeFromLeft(trackHead::patternsWidth(getWidth())).reduced(0, 3));
	glance.setBounds(area.withTrimmedLeft(PAD).withTrimmedRight(PAD));
}

void TrackLine::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const bool over = isMouseOver();
	g.setColour(juce::Colour(over ? p.charcoal : p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), CORNER);
	auto text = getLocalBounds().withRight(switches.getX() - GAP).withTrimmedLeft(trackHead::LEFT);
	IconLibrary::getInstance().draw(g, ui::IconId::caretRight, text.removeFromLeft(CARET).withSizeKeepingCentre(CARET, CARET).toFloat(), juce::Colour(over ? p.warmWhite : p.mediumGrey));
	text.removeFromLeft(GAP);
	const juce::String name(instrument::MODULE_NAMES[module]);
	g.setColour(ui::moduleInk(module));
	g.setFont(nameFont());
	g.drawText(name, text.removeFromLeft(ui::textWidth(nameFont(), name)), juce::Justification::centredLeft);
	text.removeFromLeft(GAP);
	g.setColour(juce::Colour(ui.modules.of(module).bodyOff() ? p.mediumGrey : p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(ui.modules.saidOf(module), text, juce::Justification::centredLeft, 1, 0.8f);
}

void TrackLine::mouseUp(const juce::MouseEvent &e)
{
	if (onOpen && !e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition()))
		onOpen();
}
