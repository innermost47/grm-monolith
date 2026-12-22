// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/PhraseFrame.hpp"
#include "../models/SequencerGrid.hpp"

// Draws a phrase in a frame, for the editor and for the preview that replaces a track's steps.
class PhrasePainter
{
public:
	static void curve(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, int target, juce::Colour colour, float thickness, bool filled);
	static void notes(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::Phrase &phrase, juce::Colour colour, bool labels);
	static void grid(juce::Graphics &g, const ui::PhraseFrame &frame, const instrument::SequencerGrid &grid, double snap);
	// The whole phrase at a glance: its notes, its curves and the one last edited in front.
	static void preview(juce::Graphics &g, juce::Rectangle<float> area, const instrument::Phrase &phrase, const instrument::SequencerGrid &grid, int lane, juce::Colour colour, double playhead);
	// The strip of the preview that shows the playhead at this place, in quarters.
	static juce::Rectangle<int> previewPlayhead(juce::Rectangle<float> area, const instrument::Phrase &phrase, double playhead);
	// "3.2" for the second beat of the third bar.
	static juce::String position(double quarters, const instrument::SequencerGrid &grid);

private:
	static ui::PhraseFrame previewFrame(juce::Rectangle<float> area, const instrument::Phrase &phrase);
};
