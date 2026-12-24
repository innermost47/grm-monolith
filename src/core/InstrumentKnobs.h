// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace instrument
{
	// The knobs that make the instrument of a module: its body, what excites it, and the gestures it makes. Where the module sits, what
	// plays it, its part of the keyboard and its scale are the module's, whatever instrument it holds.
	class InstrumentKnobs
	{
	public:
		using Places = std::vector<std::size_t>; // in ParameterRegistry::definitions()

		static bool carries(const std::string &suffix);
		static const std::vector<std::string> &suffixes(); // in the order of the registry
		static const Places &of(int module);			   // the same, for the knobs of this one
		static int moduleOf(std::size_t place);			   // -1: this knob belongs to no instrument
		// The modules (one bit each) that became another instrument from one sound to the next: something was picked in a list, a body, a
		// matter, what excites it. A knob that turns leaves the instrument what it is.
		static unsigned picked(const std::vector<float> &before, const std::vector<float> &after);
	};
}
