// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/FilmButton.h"

using State = instrument::FilmRecorder::State;

FilmButton::FilmButton() : RoundButton("Film the window") { show(State::Idle); }

void FilmButton::show(State state)
{
	const bool films = state == State::Filming, can = instrument::FilmRecorder::possible();
	setToggleState(films, juce::dontSendNotification);
	setEnabled(can && state != State::Ending);
	setTitle(films ? "Stop filming the window" : "Film the window");
	setTooltip(!can ? "This computer cannot film the window: it takes Windows 10 or later, for now"
			   : films ? "Stop here. What is filmed is already saved."
			   : state == State::Ending ? "The film is being finished"
										: "Film this window, with what is heard, without the metronome nor the menus that open over it");
}

void FilmButton::drawHeart(juce::Graphics &g, juce::Rectangle<float> area) const
{
	const float side = area.getWidth();
	auto camera = area.withSizeKeepingCentre(1.1f * side, 0.68f * side);
	const auto body = camera.removeFromLeft(0.72f * side);
	g.fillRoundedRectangle(body, 0.13f * side);
	juce::Path lens;
	lens.addTriangle(body.getRight() + 0.05f * side, body.getCentreY(), camera.getRight(), body.getY() + 0.06f * side, camera.getRight(), body.getBottom() - 0.06f * side);
	g.fillPath(lens, {});
}
