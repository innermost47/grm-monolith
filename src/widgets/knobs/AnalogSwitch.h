// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/window/ui.hpp"

// An on/off parameter: a button that slides in its slot, the slot lit in the accent colour when on.
class AnalogSwitch : public juce::Button
{
public:
	explicit AnalogSwitch(juce::Colour accentColour);

protected:
	void paintButton(juce::Graphics &g, bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;

private:
	juce::Colour accent;
	const ui::Palette &palette = ui::palette();

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AnalogSwitch)
};
