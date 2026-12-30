// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <juce_core/juce_core.h>
#include "core/modules/ParameterSource.h"
#include "models/scenes/SceneSound.hpp"

namespace instrument
{
	struct LiveSoundAccess
	{
		const ParameterSource *parameters = nullptr;
		// Writes a sound's values into the parameters, the session's excepted, with the names of its instruments and the rests of its knobs.
		std::function<void(const SceneSound &)> write;
		std::function<GivenNames()> names;
		std::function<std::vector<float>()> rests;
		std::function<juce::String()> presetName;
		std::function<bool()> presetDirty;
		std::function<void(const juce::String &, bool)> showPreset;
	};
}
