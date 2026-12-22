// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "Modal.h"
#include "core/ShakeConstants.hpp"

// How the Shake exciter keeps shaking a held note.
class ShakeDialog final : public Modal
{
public:
	ShakeDialog(juce::AudioProcessorValueTreeState &state, const juce::String &prefix, const juce::String &module)
		: Modal(module + " / Shake")
	{
		setMessage("Hold a note to keep shaking. On a note value, the shakes land on the beat of the transport. Once per note plays a single shake, a little different each time.");
		addParameterMenu(state, prefix + instrument::shaking::CADENCE_ID);
		addButton("Done");
	}
};
