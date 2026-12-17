// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include <juce_core/juce_core.h>
#include "core/ParameterSource.h"

namespace instrument
{
	struct LiveSoundAccess
	{
		const ParameterSource *parameters = nullptr;
		// Writes a sound's values into the parameters, the session's excepted.
		std::function<void(const std::vector<float> &)> write;
		std::function<juce::String()> presetName;
		std::function<bool()> presetDirty;
		std::function<void(const juce::String &, bool)> showPreset;
	};
}
