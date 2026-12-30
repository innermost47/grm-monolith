// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamSwitch.h"

// The control a setting of the sound takes in a grid: a switch for what is on or off, else a knob.
inline std::unique_ptr<ParamControl> makeCell(UiContext &context, const juce::String &parameterId, juce::Colour accent)
{
	if (dynamic_cast<juce::AudioParameterBool *>(context.state.getParameter(parameterId)) != nullptr)
		return std::make_unique<ParamSwitch>(context, parameterId, accent);
	return std::make_unique<ParamKnob>(context, parameterId, accent);
}
