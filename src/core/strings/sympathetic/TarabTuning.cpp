// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/sympathetic/TarabTuning.h"
#include "core/tuning/Tuning.h"

namespace instrument
{
	std::string TarabTuning::wireId(int index)
	{
		return tarab::WIRE_PREFIX + std::to_string(index + 1);
	}

	int TarabTuning::pitch(int raga, int tonic, int index, int choice)
	{
		using namespace tarab;
		if (index < 0 || index >= CAPACITY || choice < AUTOMATIC || choice == MUTED || choice >= FIRST_PIN + MIDI_KEY_COUNT)
			return -1;
		if (choice >= FIRST_PIN)
			return choice - FIRST_PIN;
		if (raga < 0 || raga >= RAGA_COUNT || tonic < MIDI_NOTE_MIN || tonic > MIDI_NOTE_MAX)
			return -1;

		const auto &degrees = DEGREES[raga];
		int note = tonic;
		if (index == 1)
			note += degrees[6] - OCTAVE_SEMITONES;
		else if (index >= 2 && index <= 8)
			note += degrees[index - 2];
		else if (index == 9 || index == 10)
			note += OCTAVE_SEMITONES;
		else if (index == 11 && degrees[7] >= 0)
			note += degrees[7];
		else if (index >= 11)
			return -1;
		// At the MIDI boundaries keep the pitch class and fold the octave.
		if (note < MIDI_NOTE_MIN)
			note += OCTAVE_SEMITONES;
		if (note > MIDI_NOTE_MAX)
			note -= OCTAVE_SEMITONES;
		return note;
	}

	const char *TarabTuning::swara(int pitch, int tonic)
	{
		return tarab::SWARA[((pitch - tonic) % OCTAVE_SEMITONES + OCTAVE_SEMITONES) % OCTAVE_SEMITONES];
	}

	std::string TarabTuning::solfege(int pitch)
	{
		return std::string(tarab::SOLFEGE[pitch % OCTAVE_SEMITONES]) + std::to_string(Tuning::octaveOf(pitch));
	}

	std::string TarabTuning::noteLabel(int pitch)
	{
		return Tuning::noteName(pitch) + " (" + std::to_string(pitch) + ")";
	}
}
