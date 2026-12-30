// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// Makes the file. While it is made the button fills up, and a click stops it.
class ExportButton final : public juce::Button
{
public:
	ExportButton() : juce::Button("Export") {}
	void show(bool busy, double part); // 0..1

private:
	void paintButton(juce::Graphics &g, bool highlighted, bool down) override;
	bool running = false;
	int percent = 0;
};
