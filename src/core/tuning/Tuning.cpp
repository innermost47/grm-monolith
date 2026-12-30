// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/tuning/Tuning.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"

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

	std::string Tuning::pitchClassName(int midiNote)
	{
		static const char *names[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
		return names[pitchClass(midiNote)];
	}

	int Tuning::pitchClass(int midiNote)
	{
		return ((midiNote % OCTAVE_SEMITONES) + OCTAVE_SEMITONES) % OCTAVE_SEMITONES;
	}

	int Tuning::octaveOf(int midiNote)
	{
		const int octave = midiNote >= 0 ? midiNote / OCTAVE_SEMITONES : -((OCTAVE_SEMITONES - 1 - midiNote) / OCTAVE_SEMITONES);
		return octave - NOTE_NAME_OCTAVE_OFFSET;
	}

	std::string Tuning::noteName(int midiNote)
	{
		return pitchClassName(midiNote) + std::to_string(octaveOf(midiNote));
	}
}
