// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include <juce_core/juce_core.h>
#include "models/window/GivenName.hpp"
#include "models/modules/ModuleInstruments.hpp"

namespace instrument
{
	// A scene's own sound: every parameter's raw value, indexed like ParameterRegistry::definitions() (the
	// global session parameters are kept but never applied), the preset it was loaded from ("" when none), the names given to its
	// instruments, and where a double-click brings its knobs back (KnobRests). A module may play several instruments, one pattern
	// after the other: these are the values of the ones that are shown (PatternInstruments).
	struct SceneSound
	{
		std::vector<float> values;
		juce::String preset;
		bool dirty = false;
		GivenNames names;
		std::vector<float> rests;
		SceneInstruments instruments;
		bool operator==(const SceneSound &other) const
		{
			return values == other.values && preset == other.preset && dirty == other.dirty && names == other.names && rests == other.rests && instruments == other.instruments;
		}
	};
}
