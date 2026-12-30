// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include <map>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "models/window/GivenName.hpp"

namespace instrument
{
	// One instrument of a module: the knobs it is made of (InstrumentKnobs), where a double-click brings them back, and its names.
	struct ModulePart
	{
		std::vector<float> values, rests;
		ModuleNames names;

		bool sameAs(const ModulePart &other) const { return values == other.values && names == other.names; } // they sound the same, under the same name
		bool operator==(const ModulePart &other) const { return sameAs(other) && rests == other.rests; }
	};

	// The instruments a module plays in a scene, from one pattern of its track to the next. The knobs of the one that is shown are those of
	// the scene's sound, the others wait here.
	struct ModuleInstruments
	{
		std::array<std::uint8_t, SEQ_PATTERNS> of{}; // the number of the instrument of each pattern
		std::uint8_t settled = 1;					 // one bit a pattern: it keeps its instrument even while it is blank (the first one, and those one was chosen for)
		std::uint8_t shown = 0;
		std::map<int, ModulePart> others;

		int number(int pattern) const { return of[static_cast<std::size_t>(pattern)]; }
		bool isSettled(int pattern) const { return (settled >> pattern & 1u) != 0; }
		bool isPlain() const { return others.empty() && settled == 1 && shown == 0 && of == decltype(of){}; } // one instrument, for all of them
		bool operator==(const ModuleInstruments &other) const { return of == other.of && settled == other.settled && shown == other.shown && others == other.others; }
	};
	using SceneInstruments = std::array<ModuleInstruments, NUM_MODULES>;
}
