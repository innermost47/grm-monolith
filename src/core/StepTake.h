// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <map>
#include <optional>
#include <vector>
#include "core/RewriteTurns.h"
#include "models/PhraseTouch.hpp"
#include "models/SequencerData.h"
#include "models/StepValues.hpp"
#include "models/TakeRules.hpp"

namespace instrument
{
	// Writes what the keys play in the steps of a pattern, each note on the nearest one. A note that comes ahead of its step waits until
	// the playhead has reached it, not to be heard twice.
	class StepTake
	{
	public:
		void open(PatternId written) { pattern = written; }
		void add(const PhraseTouch &touch, const TakeRules &rules, SequencerData &data);
		void follow(int playhead, SequencerData &data); // the step that plays, -1 for none
		// Closes what is held. The pattern is given back as it was; what the take made of it comes out, by step.
		std::map<int, StepValues> finish(SequencerData &data);

	private:
		struct Note
		{
			int step = 0, key = 0, note = 0; // what was pressed, what a step can hold
			float velocity = 0.0f;
			double song = 0.0;
			bool held = true, written = false, hold = false;
		};
		static constexpr double HOLDS = 1.5; // steps: a longer note is a held one
		void press(const PhraseTouch &touch, const TakeRules &rules, SequencerData &data);
		void write(Note &note, SequencerData &data);
		void change(int step, const StepValues &values, SequencerData &data);
		PatternId pattern;
		std::vector<Note> notes; // those that wait, or are held
		std::map<int, StepValues> before;
		RewriteTurns turns;
	};
}
