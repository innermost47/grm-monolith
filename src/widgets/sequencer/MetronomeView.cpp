// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/MetronomeView.h"
#include "PluginProcessor.h"
#include "models/sequencer/SongPlace.hpp"

namespace
{
	constexpr int PER_ROW = 8; // dots
	constexpr float PITCH = 11.0f, DOT = 3.2f, FIRST = 4.6f;
}

MetronomeView::MetronomeView(UiContext &context) : ui(context), data(context.processor.getSequencerData())
{
	setName("Metronome dots");
	if (!ui.processor.isHostDriven())
	{
		click = std::make_unique<IconButton>(ui::IconId::metronome, "Click on every beat, while the song plays", IconButton::Behaviour::toggle);
		click->setName("Metronome");
		click->setToggleState(data.metronome.load(), juce::dontSendNotification);
		click->onClick = [this] { data.metronome.store(click->getToggleState()); };
		addAndMakeVisible(*click);
	}
	ui.frames.add(this);
}

MetronomeView::~MetronomeView() { ui.frames.remove(this); }

void MetronomeView::frame(double)
{
	const auto place = instrument::SongPlace::unpacked(data.songPlace.load());
	const int beat = place.bar < 0 ? -1 : place.beat, beats = data.grid().numerator();
	if (click != nullptr && click->getToggleState() != data.metronome.load())
		click->setToggleState(data.metronome.load(), juce::dontSendNotification);
	if (beat == shownBeat && beats == shownBeats)
		return;
	shownBeat = beat;
	shownBeats = beats;
	repaint();
}

void MetronomeView::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, getLocalBounds().toFloat());
	auto area = getLocalBounds().toFloat().reduced(9.0f, 0.0f);
	if (click != nullptr)
		area.setLeft(static_cast<float>(click->getRight()) + 4.0f);
	const int rows = (shownBeats + PER_ROW - 1) / PER_ROW, across = juce::jmin(shownBeats, PER_ROW);
	const float pitch = juce::jmin(PITCH, area.getWidth() / static_cast<float>(juce::jmax(1, across)));
	for (int i = 0; i < shownBeats; ++i)
	{
		const juce::Point<float> at(area.getCentreX() + pitch * (static_cast<float>(i % PER_ROW) - 0.5f * static_cast<float>(across - 1)),
									area.getCentreY() + PITCH * (static_cast<float>(i / PER_ROW) - 0.5f * static_cast<float>(rows - 1)));
		const float radius = i == 0 ? FIRST : DOT;
		g.setColour(juce::Colour(i == shownBeat ? p.amber : p.darkGrey));
		g.fillEllipse(juce::Rectangle<float>(2.0f * radius, 2.0f * radius).withCentre(at));
	}
}

void MetronomeView::resized()
{
	if (click != nullptr)
		click->setBounds(getLocalBounds().withWidth(38).reduced(4, 5));
}
