// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/video/FilmRecorder.h"
#include "widgets/recording/RoundButton.h"

// Films the window with the master: a small camera.
class FilmButton final : public RoundButton
{
public:
	FilmButton();
	void show(instrument::FilmRecorder::State state);

private:
	void drawHeart(juce::Graphics &g, juce::Rectangle<float> area) const override;
};
