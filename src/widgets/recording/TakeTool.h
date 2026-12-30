// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/window/ui.hpp"

// A button that says what it does, after its icon.
class TakeTool final : public juce::Button
{
public:
	TakeTool(const juce::String &text, ui::IconId icon) : juce::Button(text), icon(icon) { setTitle(text); }
	int usualWidth() const;

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
	const ui::IconId icon;
};
