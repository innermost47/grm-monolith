// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/rolls/Phrase.hpp"
#include "models/rolls/PitchPoint.hpp"

namespace instrument
{
	// What a hand draws of a melody goes with its notes (PhraseNote::contour): the line of the voice around them, and its vibrato.
	class VoiceBrush
	{
	public:
		static void draw(Phrase &phrase, const std::vector<PitchPoint> &line); // on the notes it crosses; it writes none
		// `semitones`: on each side of the line that was there. Over an older vibrato, in its place.
		static void shake(Phrase &phrase, double from, double to, double semitones, double rate, double secondsPerQuarter);
		static void straighten(PhraseNote &note);

	private:
		static void lay(PhraseNote &note, double from, double to, const std::vector<GesturePoint> &points, float tolerance);
	};
}
