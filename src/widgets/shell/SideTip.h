// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// The name of what the mouse is over, at once and right beside it: for a column of icons, where nothing else is written.
class SideTip final : public juce::Component
{
public:
	SideTip();

	void showBeside(const juce::Component &target, const juce::String &text); // within its own parent
	void hide() { setVisible(false); }
	const juce::String &getText() const { return shown; }
	void paint(juce::Graphics &g) override;

private:
	juce::String shown;
};
