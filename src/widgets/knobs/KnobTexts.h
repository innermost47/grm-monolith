// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/sympathetic/TarabConstants.hpp"

// What a few knobs say in place of their number, wherever they are shown.
namespace knobTexts
{
	inline juce::String bodyListen(double share)
	{
		return share <= 0.0 ? juce::String("String") : share >= 1.0 ? juce::String("Body") : juce::String(juce::roundToInt(100.0 * share)) + " % body";
	}

	inline juce::String tarabPickup(double db) { return db <= -instrument::tarab::PICKUP_LIMIT_DB ? juce::String("Mute") : juce::String(db, 1) + " dB"; }

	// The text of the knob with this suffix, nothing when its number is enough.
	inline std::function<juce::String(double)> of(const juce::String &suffix)
	{
		if (suffix == instrument::body::LISTEN_ID)
			return bodyListen;
		if (suffix == instrument::tarab::LEVEL_ID)
			return tarabPickup;
		return {};
	}
}
