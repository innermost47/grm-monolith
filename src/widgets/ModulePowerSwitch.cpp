// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "ModulePowerSwitch.h"
#include "../core/ModulePower.hpp"
#include "../core/ParameterRegistry.h"

namespace
{
	int moduleOf(const juce::String &prefix)
	{
		int module = 0;
		while (module < instrument::NUM_MODULES - 1 && prefix != juce::String(instrument::ParameterRegistry::modulePrefix(module)))
			++module;
		return module;
	}

	float valueOf(const juce::RangedAudioParameter &parameter) { return parameter.convertFrom0to1(parameter.getValue()); }
}

ModulePowerSwitch::ModulePowerSwitch(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, juce::Colour accentColour)
	: AnalogSwitch(accentColour), powerParameter(*state.getParameter(prefix + instrument::power::ID)), bodyParameter(*state.getParameter(prefix + "geom")),
	  firstBody(instrument::power::FIRST_BODIES[moduleOf(prefix)]),
	  powerLink(powerParameter, [this](float) { show(); }), bodyLink(bodyParameter, [this](float) { show(); })
{
	setName(prefix + instrument::power::ID);
	setTooltip("Switch this module on or off. Off, it keeps its body and its knobs.");
	setClickingTogglesState(false); // the parameters say what is shown
	show();
}

void ModulePowerSwitch::show()
{
	const int body = juce::roundToInt(valueOf(bodyParameter));
	setToggleState(instrument::power::soundingBody(valueOf(powerParameter), body) != instrument::GEOM_OFF, juce::dontSendNotification);
}

void ModulePowerSwitch::switchOn()
{
	if (juce::roundToInt(valueOf(bodyParameter)) == instrument::GEOM_OFF)
		bodyLink.setValueAsCompleteGesture(static_cast<float>(firstBody));
	powerLink.setValueAsCompleteGesture(1.0f);
}

void ModulePowerSwitch::clicked()
{
	const bool wanted = !getToggleState();
	if (wanted)
		switchOn();
	else
		powerLink.setValueAsCompleteGesture(0.0f);
	if (onTurn)
		onTurn(wanted);
}
