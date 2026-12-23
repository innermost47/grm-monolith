// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/PhraseFrame.hpp"
#include "../models/SequencerGrid.hpp"

// Draws a phrase in a frame, whoever shows it.
class PhrasePainter
{
public:
	static void curve(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, int target, juce::Colour colour, float thickness, bool filled);
	static void notes(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, juce::Colour colour, bool labels);
	static void grid(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::SequencerGrid &grid, double snap);
	// "3.2" for the second beat of the third bar.
	static juce::String position(double quarters, const instrument::SequencerGrid &grid);
};
