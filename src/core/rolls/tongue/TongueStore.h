// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <juce_core/juce_core.h>
#include "models/rolls/SongDice.hpp"

namespace instrument
{
	// The dice of a song, as a session keeps them: in signs, never in numbers.
	class TongueStore
	{
	public:
		static void write(juce::XmlElement &phrase, const SongDice &dice);
		static SongDice read(const juce::XmlElement &phrase);
	};
}
