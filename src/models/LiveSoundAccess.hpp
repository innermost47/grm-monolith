// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <juce_core/juce_core.h>
#include "core/ParameterSource.h"
#include "models/PatternSound.hpp"

namespace instrument
{
	struct LiveSoundAccess
	{
		const ParameterSource *parameters = nullptr;
		// Writes a sound's values into the parameters, the session's excepted, and calls its instruments by their names.
		std::function<void(const PatternSound &)> write;
		std::function<GivenNames()> names;
		std::function<juce::String()> presetName;
		std::function<bool()> presetDirty;
		std::function<void(const juce::String &, bool)> showPreset;
	};
}
