// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"
#include "models/drums/DrumPad.hpp"

namespace instrument
{
	// The name somebody gave a thing. It holds while the thing is what was named: another one has its own.
	struct GivenName
	{
		juce::String name;		 // empty: none
		juce::String instrument; // what has it: an instrument (ModuleInstrument::id), the stroke of a drum (Drums::strokeId)
		bool operator==(const GivenName &other) const { return name == other.name && instrument == other.instrument; }
	};

	// Of a module: its instrument, and the strokes of its pads when it is a drum.
	struct ModuleNames
	{
		GivenName instrument;
		std::array<GivenName, static_cast<std::size_t>(DRUM_PADS)> pads;
		GivenName librarySound{}; // independent of the editable instrument label
		bool personal = false;
		bool operator==(const ModuleNames &other) const
		{
			return instrument == other.instrument && pads == other.pads && librarySound == other.librarySound && personal == other.personal;
		}
	};
	using GivenNames = std::array<ModuleNames, NUM_MODULES>;
}
