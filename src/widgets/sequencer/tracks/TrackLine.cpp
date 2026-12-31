// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/tracks/TrackLine.h"
#include "core/modules/ParameterRegistry.h"
#include "models/window/ui.hpp"
#include "widgets/sequencer/tracks/TrackHead.hpp"

namespace
{
	constexpr int GAP = 5, AFTER_NAME = 2, MOST_BUTTON = 24, MOST_DIAL = 40, PAD = 8, OFFER = 20; // px
	constexpr float CORNER = 10.0f, EDGE = 1.5f;
}

TrackLine::TrackLine(UiContext &context, int m, StepSheet &shared) : ui(context), module(m), fold(context, m, FoldButton::Track::Folded), switches(context, m), patterns(context, m, shared.clipboard), glance(context, m, shared), dial(context, m), rolls(context, m), ribbons(context, m)
{
	setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "line");
	setWantsKeyboardFocus(true); // for the shortcuts, which the sequencer hears
	fold.onClick = [this] { if (onOpen) onOpen(); };
	glance.onChoose = [this] { if (onChoose) onChoose(); };
	addAndMakeVisible(fold);
	switches.onPhrase = [this] { if (onPhrase) onPhrase(); };
	addAndMakeVisible(switches);
	addAndMakeVisible(patterns);
	addAndMakeVisible(glance);
	dial.setName(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + "line_dial");
	dial.setInterceptsMouseClicks(false, false); // a click chooses the track, there as elsewhere
	addAndMakeVisible(dial);
	addChildComponent(rolls);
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
	ribbons.setVisible(itself);
	offers = RollOffer::isDue(ui, module);
	rolls.setVisible(offers);
	resized();
	repaint();
}

void TrackLine::frame(double)
{
	if (isShowing() && (shown != ui.modules.version() || itself != ui.modules.of(module).playsItself() || (offers != RollOffer::isDue(ui, module) && !glance.isMouseOver()))) // the steps do not move under the hand that writes them
		refresh();
	if (const bool now = ui.view.module.load() == module; std::exchange(chosen, now) != now)
		repaint();
	dial.show(itself ? instrument::LoopFace{0} : glance.face());
}

void TrackLine::resized()
{
	auto area = getLocalBounds();
	auto head = area.removeFromLeft(trackHead::WIDTH);
	const int side = juce::jmin(MOST_BUTTON, getHeight() - 6);
	const auto turning = area.removeFromRight(trackHead::LOOP);
	dial.setBounds(turning.withSizeKeepingCentre(juce::jmin(MOST_DIAL, getHeight()), juce::jmin(MOST_DIAL, getHeight())));
	head.removeFromRight(2 * trackHead::BETWEEN); // the last switch is not a pattern
	switches.setBounds(head.removeFromRight(TrackSwitches::widthFor(side)).withSizeKeepingCentre(TrackSwitches::widthFor(side), side));
	fold.setBounds(getLocalBounds().withRight(switches.getX() - GAP));
	patterns.setBounds(area.removeFromLeft(trackHead::patternsWidth(getWidth())).reduced(0, 3));
	area = area.withTrimmedLeft(PAD).withTrimmedRight(PAD);
	if (offers)
		area.removeFromLeft(PAD + rolls.place(area.withWidth(area.getWidth() / 2).withSizeKeepingCentre(area.getWidth() / 2, juce::jmin(OFFER, area.getHeight()))));
	glance.setBounds(area);
	ribbons.setBounds(glance.getBounds().reduced(0, 3)); // its time runs above that of the others
}

void TrackLine::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), CORNER);
	if (ui.view.module.load() == module)
	{
		g.setColour(ui::moduleColour(module));
		g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(0.5f * EDGE), CORNER, EDGE);
	}
	const auto text = fold.getBounds().withLeft(fold.nameEnd() + AFTER_NAME);
	g.setColour(juce::Colour(ui.modules.of(module).bodyOff() ? p.mediumGrey : p.warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawFittedText(ui.modules.saidOf(module), text, juce::Justification::centredLeft, 2, 0.8f);
}

void TrackLine::mouseUp(const juce::MouseEvent &e)
{
	if (onChoose && !e.mods.isPopupMenu() && getLocalBounds().contains(e.getPosition()))
		onChoose();
}
