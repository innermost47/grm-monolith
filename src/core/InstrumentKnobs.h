// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstddef>
#include <string>
#include <vector>

namespace instrument
{
	struct SceneSound;
	// Each pattern owns all module parameters. Library sounds carry only the instrument itself.
	class InstrumentKnobs
	{
	public:
		using Places = std::vector<std::size_t>; // in ParameterRegistry::definitions()

		static const std::vector<std::string> &library();
		static unsigned changed(const SceneSound &before, const SceneSound &after);
		static bool carries(const std::string &suffix);
		static const std::vector<std::string> &suffixes(); // in the order of the registry
		static const Places &of(int module);			   // the same, for the knobs of this one
		static int moduleOf(std::size_t place);			   // -1: this knob belongs to no instrument
		// The modules (one bit each) that became another instrument from one sound to the next: something was picked in a list, a body, a
		// matter, what excites it. A knob that turns leaves the instrument what it is.
		static unsigned picked(const std::vector<float> &before, const std::vector<float> &after);
	};
}
