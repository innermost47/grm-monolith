// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"

// One octave of keys, each with the stroke it plays on the chosen drum.
class DrumKeyboard final : public juce::Component
{
public:
	void setDrum(int id, bool strokes);
	void paint(juce::Graphics &) override;

private:
	void paintKey(juce::Graphics &, juce::Rectangle<float> area, int semitone, bool black) const;
	const ui::Palette palette;
	const ui::Typography type;
	const ui::Spacing space;
	const ui::Borders borders;
	int drum = 0;
	bool plays = false;
};
