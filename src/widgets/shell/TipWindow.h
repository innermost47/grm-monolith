// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// The words that come beside what the mouse is on. Hidden by choice, they still say why something is grey, which nothing else does.
class TipWindow final : public juce::TooltipWindow
{
public:
	TipWindow(juce::Component *parent, int delayMs, const bool &wanted) : juce::TooltipWindow(parent, delayMs), shown(wanted) {}
	juce::String getTipFor(juce::Component &c) override { return shown || !c.isEnabled() ? juce::TooltipWindow::getTipFor(c) : juce::String(); }

private:
	const bool &shown;
};
