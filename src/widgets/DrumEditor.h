// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "DrumKeyboard.h"
#include "KeyboardOptions.h"
#include "KnobWriter.h"
#include "KeyTimingControl.h"
#include "../models/ui.hpp"

// The drum a membrane is: choosing one builds it (dimensions, skin, hands), then every knob still turns.
class DrumEditor final : public juce::Component
{
public:
	DrumEditor(juce::AudioProcessorValueTreeState &, const juce::String &prefix, std::function<unsigned()> strokes);
	void resized() override;

private:
	void choose(int drum);
	void refresh();

	const KnobWriter knobs;
	const ui::Dimensions sizes;
	const ui::Spacing space;
	const ui::Typography type;
	const ui::Palette &palette = ui::palette();
	juce::ComboBox drums, voicing;
	KeyboardOptions range;
	KeyTimingControl delay;
	juce::Label hint;
	DrumKeyboard keyboard;
	int drum = 0;
	bool tracked = false;
	juce::ParameterAttachment drumLink, trackLink;
	juce::AudioProcessorValueTreeState::ComboBoxAttachment voicingLink;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DrumEditor)
};
