// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/rolls/NoteVoice.hpp"
#include "models/rolls/PhraseFrame.hpp"
#include "models/sequencer/SequencerGrid.hpp"

// Draws a phrase in a frame, whoever shows it.
class PhrasePainter
{
public:
	static void curve(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, int target, juce::Colour colour, float thickness, bool filled);
	// Each note as it sounds: thick when it is played hard, pale when what strikes it is hard, bent as its pitch goes, fading as it
	// dies away.
	static void notes(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, const instrument::NoteVoice &voice, juce::Colour colour, bool labels);
	// On a grid: where the hand played each note, and how far it was brought.
	static void played(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, juce::Colour colour);
	static void grid(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::SequencerGrid &grid, double snap);
	// "3.2" for the second beat of the third bar.
	static juce::String position(double quarters, const instrument::SequencerGrid &grid);
};
