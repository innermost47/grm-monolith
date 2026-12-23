// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/Phrase.hpp"
#include "models/PitchPoint.hpp"

namespace instrument
{
	// The pitch of a phrase as one line: its held notes, moved by the curve of their Tune knob. A drone is written so, in
	// place of note after note; the notes and the curve stay those of any phrase.
	class PhraseLine
	{
	public:
		using Line = std::vector<PitchPoint>;
		static void hold(Phrase &phrase, int note, float velocity); // one note, from end to end
		// Draws the line; where nothing sounded, a note is held under it. `knob`: semitones where Tune stands, on which the
		// phrase goes on around the line.
		static void write(Phrase &phrase, const Line &line, double knob);
		static void silence(Phrase &phrase, double from, double to);
		// The pitch at a moment something sounds.
		static double pitchAt(const Phrase &phrase, const PhraseNote &note, double time, double knob);

	private:
		static void holdUnder(Phrase &phrase, double from, double to, int note);
		static constexpr double TOUCHING = 1e-6; // quarter notes: two notes one after the other
		static constexpr float TOLERANCE = 0.05f; // semitones a straight line may miss
	};
}
