// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_core/juce_core.h>
#include "core/CoreConstants.hpp"

namespace instrument
{
	// The name somebody gave the instrument of a module. It holds while the module is that instrument: another one has its own.
	struct GivenName
	{
		juce::String name;		 // empty: none
		juce::String instrument; // the one that has it (ModuleInstrument::id)
		bool operator==(const GivenName &other) const { return name == other.name && instrument == other.instrument; }
	};
	using GivenNames = std::array<GivenName, NUM_MODULES>;
}
