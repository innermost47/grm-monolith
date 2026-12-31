// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include "models/speech/Syllable.hpp"

namespace instrument
{
	// A syllable in signs of the phonetic alphabet, as a session keeps it: "s|i|l". The numbers of the sounds may change, their signs never do.
	class SyllableSigns
	{
	public:
		static juce::String write(const Syllable &syllable);
		static Syllable read(const juce::String &signs); // what it does not know is left out
	};
}
