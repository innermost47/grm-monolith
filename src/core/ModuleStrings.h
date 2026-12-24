// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "models/ModuleGeom.hpp"
#include "models/StringSet.hpp"

namespace instrument
{
	// What the strings of a module are, from its settings, whoever reads them.
	class ModuleStrings
	{
	public:
		ModuleStrings(const juce::AudioProcessorValueTreeState &state, int module);
		bool any() const { return strung; }
		bool playsItself() const { return itself; } // a tanpura
		StringSet set() const { return kind; }

		static bool present(int soundingBody, bool followsNotes) { return soundingBody == GEOM_STRING && followsNotes; }
		static bool isTanpura(bool present, int set) { return present && set == Tanpura; }

	private:
		bool strung = false, itself = false;
		StringSet kind{};
	};
}
