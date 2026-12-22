// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RoomCard.h"
#include "../models/ui.hpp"
#include "../core/CoreConstants.hpp"

RoomCard::RoomCard(UiContext &context) : ui(context), plan(context, false)
{
	setName("Room card");
	stage.onClick = [this] { ui.show(instrument::MainView::Stage, -1); };
	addAndMakeVisible(plan);
	addAndMakeVisible(stage);
	ui.frames.add(this);
}

RoomCard::~RoomCard() { ui.frames.remove(this); }

void RoomCard::frame(double)
{
	const bool on = ui.state.getRawParameterValue(instrument::ROOM_ON_ID)->load() >= 0.5f;
	const auto now = on ? juce::String(ui.state.getRawParameterValue("coup_room")->load(), 1) + " m, " + ui.state.getParameter("coup_walls")->getCurrentValueAsText().toLowerCase() : juce::String("Off, every module dry");
	if (now == text)
		return;
	text = now;
	plan.setAlpha(on ? 1.0f : 0.4f);
	repaint();
}

void RoomCard::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
	g.drawText("Room", 14, 0, 90, 46, juce::Justification::centredLeft);
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(text, getLocalBounds().removeFromBottom(30).reduced(8, 0), juce::Justification::centred);
}

void RoomCard::resized()
{
	auto area = getLocalBounds();
	auto head = area.removeFromTop(46);
	stage.setBounds(head.removeFromRight(118).reduced(8, 8));
	plan.setBounds(area.withTrimmedBottom(30).reduced(4, 0));
}
