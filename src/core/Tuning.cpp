// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/Tuning.h"
#include <cmath>
#include "core/CoreConstants.hpp"

namespace instrument
{
	double Tuning::noteFrequency(double midiNote)
	{
		return A4_FREQUENCY * std::pow(2.0, (midiNote - A4_MIDI_NOTE) / SEMITONES_PER_OCTAVE);
	}

	double Tuning::noteOf(double frequency)
	{
		return A4_MIDI_NOTE + SEMITONES_PER_OCTAVE * std::log2(frequency / A4_FREQUENCY);
	}
}
