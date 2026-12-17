// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/Theme.hpp"
#include <cstdio>

namespace
{
	bool modulationCycle(juce::Slider &knob, juce::Component &control)
	{
		using Theme = grm::CustomLookAndFeel;
		Theme::setModulation(knob, 0.25f);
		if (Theme::modulation(knob) != 0.25f)
			return false;

		control.setEnabled(false);
		if (Theme::modulation(knob))
			return false; // A paint can precede the next animation frame.
		for (float amount : {0.5f, 0.0f, -0.5f})
		{
			Theme::setModulation(knob, amount);
			if (Theme::modulation(knob))
				return false;
		}

		control.setEnabled(true);
		if (Theme::modulation(knob))
			return false; // No stale position before the first fresh frame.
		Theme::setModulation(knob, 0.0f);
		if (Theme::modulation(knob) != 0.0f)
			return false;
		Theme::setModulation(knob, -0.25f);
		if (Theme::modulation(knob) != -0.25f)
			return false;
		Theme::setModulation(knob, std::nullopt);
		return !Theme::modulation(knob);
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::Component panel;
	juce::Slider knob(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox);
	panel.addAndMakeVisible(knob);
	const bool direct = modulationCycle(knob, knob);
	const bool inherited = modulationCycle(knob, panel);
	std::printf("[%s] disable and restore the knob\n", direct ? "PASS" : "FAIL");
	std::printf("[%s] disable and restore the parent panel\n", inherited ? "PASS" : "FAIL");
	return direct && inherited ? 0 : 1;
}
