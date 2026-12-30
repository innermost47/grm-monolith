// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/rolls/NoteMoment.hpp"
#include "models/rolls/NoteVoice.hpp"
#include "models/rolls/Phrase.hpp"

namespace instrument
{
	// A note of a phrase as it sounds, from its velocity, the knobs and the curves over them. A struck note has its force and
	// its hardness from the moment of the stroke; a held one follows them.
	class NoteTraits
	{
	public:
		static constexpr LfoTarget SHOWN[] = {LfoForce, LfoHardness, LfoLoss, LfoPitch}; // the knobs a note tells
		// `count` moments evenly spread over [from, to], inside the note.
		static std::vector<NoteMoment> along(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, double from, double to, int count);
		// Whether a curve moves one of those knobs.
		static bool moves(const Phrase &phrase, const NoteVoice &voice);
		// Where the knob stands as the note starts.
		static float travel(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, int target);
		// Seconds until a note is 40 dB lower, as it starts; 0 when it is held.
		static double fall(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice);

	private:
		static float at(const Phrase &phrase, const NoteVoice &voice, int target, double time);
		static double rate(const Phrase &phrase, const PhraseNote &note, const NoteVoice &voice, double time);
	};
}
