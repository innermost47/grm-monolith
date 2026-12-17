// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_core/juce_core.h>

namespace instrument
{
	// A pattern's own sound: every parameter's raw value, indexed like ParameterRegistry::definitions() (the
	// session's ones are kept but never applied), and the preset it was loaded from ("" when none).
	struct PatternSound
	{
		std::vector<float> values;
		juce::String preset;
		bool dirty = false;
		bool operator==(const PatternSound &other) const
		{
			return values == other.values && preset == other.preset && dirty == other.dirty;
		}
	};
}
