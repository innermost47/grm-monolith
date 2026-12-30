// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <string>

// Something a gesture can move, as a switch: its icon, its name, and a lamp in the colour of the module whose gesture moves it.
class TargetSwitch final : public juce::Button
{
public:
	TargetSwitch(int module, const juce::String &text, const std::string &iconFile);
	void setLamp(int module); // -1: nobody moves it

private:
	void paintButton(juce::Graphics &g, bool highlighted, bool down) override;
	const int own;
	const juce::String label;
	const std::string icon;
	int lamp = -1;
};
