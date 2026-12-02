// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/FactoryPreset.hpp"
#include "models/Settings.hpp"

namespace instrument
{
	// The factory sounds, built from measured dimensions and materials of real instruments.
	class FactoryPresetLibrary
	{
	public:
		static const std::vector<FactoryPreset> &presets();

		// Every parameter's value for `preset`: the defaults, overridden by the preset.
		static Settings settingsOf(const FactoryPreset &preset);
	};
}
