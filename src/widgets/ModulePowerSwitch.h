// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "AnalogSwitch.h"

// Switches a module on or off. It shows what sounds: a module without a body is off too, and gets one when switched on.
class ModulePowerSwitch final : public AnalogSwitch
{
public:
	ModulePowerSwitch(juce::AudioProcessorValueTreeState &, const juce::String &prefix, juce::Colour accentColour);
	void switchOn();
	std::function<void(bool on)> onTurn; // by a hand, here

private:
	void clicked() override;
	void show();

	juce::RangedAudioParameter &powerParameter, &bodyParameter;
	const int firstBody;
	juce::ParameterAttachment powerLink, bodyLink;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ModulePowerSwitch)
};
