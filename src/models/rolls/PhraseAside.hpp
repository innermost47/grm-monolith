// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "models/gestures/GesturePoint.hpp"
#include "models/rolls/PhraseNote.hpp"

namespace instrument
{
	// What a track wrote before it went back to its steps, kept for its return.
	struct PhraseAside
	{
		std::vector<PhraseNote> notes;
		std::vector<GesturePoint> pitch; // the line of a drone, which its steps do not follow
		std::vector<PhraseNote> steps;	 // what the steps said when it left
		bool chords = false;			 // see Phrase

		bool empty() const { return notes.empty() && pitch.empty(); }
		bool operator==(const PhraseAside &o) const { return notes == o.notes && pitch == o.pitch && steps == o.steps && chords == o.chords; }
	};
}
