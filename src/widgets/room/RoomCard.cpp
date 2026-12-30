// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomCard.h"
#include "models/window/ui.hpp"
#include "core/engine/CoreConstants.hpp"

namespace
{
	constexpr int HEAD = 46, FOOT = 30, WRITTEN_FROM = 170; // px: shorter, the picture has the place of the text
}

RoomCard::RoomCard(UiContext &context) : ui(context), plan(context, false)
{
	setName("Room card");
	open.onClick = [this] { ui.show(instrument::MainView::Room, -1); };
	addAndMakeVisible(plan);
	addAndMakeVisible(open);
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
	g.drawText("Room", 14, 0, 90, HEAD, juce::Justification::centredLeft);
	if (getHeight() < WRITTEN_FROM)
		return;
	g.setColour(juce::Colour(ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.drawText(text, getLocalBounds().removeFromBottom(FOOT).reduced(8, 0), juce::Justification::centred);
}

void RoomCard::resized()
{
	auto area = getLocalBounds();
	auto head = area.removeFromTop(HEAD);
	open.setBounds(head.removeFromRight(118).reduced(8, 8));
	plan.setBounds(area.withTrimmedBottom(getHeight() < WRITTEN_FROM ? 4 : FOOT).reduced(4, 0));
}
