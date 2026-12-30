// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeFinish.h"
#include "core/recording/TakeSession.h"
#include "models/window/ui.hpp"

namespace
{
	constexpr int PAD = 14, HEAD = 30, KNOB = 70, KNOB_HEIGHT = 92, PILL = 32; // px
	constexpr double LONGEST = 20.0, HALFWAY = 3.0;							  // s: under half of the turn, the short ones
	juce::NormalisableRange<double> range()
	{
		juce::NormalisableRange<double> made(0.0, LONGEST, 0.1);
		made.setSkewForCentre(HALFWAY);
		return made;
	}
	juce::String told(double seconds) { return juce::String(seconds, 1) + " s"; }
}

TakeFinish::TakeFinish(instrument::TakeSession &session) : take(session), fadeIn("Fade in", range(), 0.0, told), fadeOut("Fade out", range(), 0.0, told)
{
	setName("Finish");
	wire(fadeIn, true);
	wire(fadeOut, false);
	fadeIn.setHelp("How long the take takes to come. On the picture: its handle, at the top left");
	fadeOut.setHelp("How long the take takes to go. On the picture: its handle, at the top right");
	back.setTooltip("Everything is heard again as it was played. It can be undone");
	back.onClick = [this]
	{
		take.act(instrument::TakeAct::StartOver);
		if (onAct)
			onAct();
	};
	said.setJustificationType(juce::Justification::centredTop);
	said.setInterceptsMouseClicks(false, false);
	for (auto *one : std::initializer_list<juce::Component *>{&fadeIn, &fadeOut, &back, &said})
		addAndMakeVisible(one);
	refresh();
}

void TakeFinish::wire(ValueKnob &knob, bool in)
{
	knob.onGrab = [this]
	{
		held = true;
		take.grabFades();
	};
	knob.onTurn = [this, in](double seconds)
	{
		auto fades = take.edit().fades();
		(in ? fades.in : fades.out) = static_cast<std::int64_t>(seconds * take.rate());
		if (!held) // a key: a gesture of its own
			take.grabFades();
		take.fade(fades);
		if (!held)
			take.releaseFades();
	};
	knob.onRelease = [this]
	{
		held = false;
		take.releaseFades();
	};
}

void TakeFinish::refresh()
{
	const auto &fades = take.edit().fades();
	fadeIn.show(take.seconds(fades.in));
	fadeOut.show(take.seconds(fades.out));
	for (auto *knob : {&fadeIn, &fadeOut})
		knob->setEnabled(take.isThere());
	back.setEnabled(take.can(instrument::TakeAct::StartOver));
	const auto &p = ui::palette();
	const bool bad = take.problem().isNotEmpty();
	said.setColour(juce::Label::textColourId, bad ? juce::Colour(p.terracottaLight) : juce::Colour(p.mediumGrey).brighter(0.3f));
	said.setText(bad ? take.problem() : juce::String("The take stays as it was played."), juce::dontSendNotification);
}

void TakeFinish::paint(juce::Graphics &g)
{
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	g.setColour(juce::Colour(ui::palette().gold));
	g.setFont(juce::FontOptions(ui::Typography{}.regular, juce::Font::bold));
	g.drawText("Finish", getLocalBounds().reduced(PAD, 8).removeFromTop(HEAD), juce::Justification::centredLeft);
}

void TakeFinish::resized()
{
	auto area = getLocalBounds().reduced(PAD, 8);
	area.removeFromTop(HEAD + 4);
	auto knobs = area.removeFromTop(juce::jmin(KNOB_HEIGHT, juce::jmax(60, area.getHeight() - 2 * PILL - 12)));
	fadeIn.setBounds(knobs.removeFromLeft(knobs.getWidth() / 2).withSizeKeepingCentre(KNOB, knobs.getHeight()));
	fadeOut.setBounds(knobs.withSizeKeepingCentre(KNOB, knobs.getHeight()));
	said.setBounds(area.removeFromBottom(PILL + 4));
	back.setBounds(area.removeFromBottom(PILL));
}
