// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/BreathMark.hpp"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// What a hand draws on the notes of a flute goes to its written breath (BREATH_LANE): a leap to the next stage of the pipe, or a
	// vibrato, over whatever was written there. Free of any interface.
	class BreathBrush
	{
	public:
		static void climb(Phrase &phrase, double from, double to, bool stopped);
		// `depth`: of the travel of the curve, on each side. It comes as a player's does, and never changes the stage by itself.
		static void vibrato(Phrase &phrase, double from, double to, float depth, double rate, double secondsPerQuarter, bool stopped);
		// Where the written breath makes a note climb, up over one line and down under the other one.
		static std::vector<BreathMark> climbed(const Phrase &phrase, const PhraseNote &note, bool stopped);

		static void calm(Phrase &phrase, double from, double to); // the breath the notes ask for

	private:
		static float breathAt(const Phrase &phrase, double time);
	};
}
