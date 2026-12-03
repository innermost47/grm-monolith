// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Equal temperament around A4: MIDI notes (fractional ones included) to frequencies and back.
	class Tuning
	{
	public:
		static double noteFrequency(double midiNote);
		static double noteOf(double frequency);
	};
}
