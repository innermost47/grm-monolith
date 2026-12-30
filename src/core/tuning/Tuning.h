// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace instrument
{
	// Equal temperament around A4: MIDI notes (fractional ones included) to frequencies and back.
	class Tuning
	{
	public:
		static double noteFrequency(double midiNote);
		static double noteOf(double frequency);
		// "C#3" (C3 = 60); pitchClassName gives the name without its octave ("C#").
		static std::string noteName(int midiNote);
		static std::string pitchClassName(int midiNote);
		static int pitchClass(int midiNote); // 0 for C
		static int octaveOf(int midiNote);
	};
}
