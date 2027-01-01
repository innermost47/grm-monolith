// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/recording/RoundButton.h"

// Records the master: a drop of red. Larger than the one that records notes, and alone with the one that films.
class RecordButton final : public RoundButton
{
public:
	RecordButton();
	void show(bool recording);

private:
	void drawHeart(juce::Graphics &g, juce::Rectangle<float> area) const override { g.fillEllipse(area); }
};
