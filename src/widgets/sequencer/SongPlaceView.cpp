// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/sequencer/SongPlaceView.h"
#include "PluginProcessor.h"
#include "models/sequencer/SongPlace.hpp"

SongPlaceView::SongPlaceView(UiContext &context) : ui(context), data(context.processor.getSequencerData())
{
	setName("Song place");
	setInterceptsMouseClicks(false, false);
	ui.frames.add(this);
}

SongPlaceView::~SongPlaceView() { ui.frames.remove(this); }

void SongPlaceView::frame(double)
{
	if (std::exchange(shown, data.songPlace.load()) != data.songPlace.load())
		repaint();
}

juce::String SongPlaceView::text() const
{
	const auto place = instrument::SongPlace::unpacked(shown);
	return juce::String(juce::jmax(0, place.bar) + 1).paddedLeft('0', 3) + " . " + juce::String(place.beat + 1);
}

void SongPlaceView::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(shown < 0 ? ui::palette().mediumGrey : ui::palette().warmWhite));
	g.setFont(juce::FontOptions(ui::Typography{}.title, juce::Font::bold));
	g.drawFittedText(text(), getLocalBounds(), juce::Justification::centred, 1, 0.7f);
}
