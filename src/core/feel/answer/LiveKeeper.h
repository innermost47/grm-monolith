// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "core/feel/answer/LiveStrokes.h"

namespace instrument
{
	class EditHistory;

	// What Feel adds, as the interface sees it, and how it becomes a part of the score: only when the artist asks. Thread of the interface.
	class LiveKeeper
	{
	public:
		LiveKeeper(SequencerData &sequencer, LiveStrokes &playing, EditHistory &itsHistory) : data(sequencer), strokes(playing), history(itsHistory) {}

		// The last turn of the pattern that this track shows; it has no note when there is nothing to see or to keep.
		const LiveTurn &shown(int track);
		// Written where they were heard, with those of the modules of the same musician (one bit each): one undo takes all of them away.
		void keep(unsigned tracks);
		// Three for two stands between the steps: once kept, a track of steps is a roll.
		bool needsRoll(int track);

	private:
		bool betweenSteps(const LiveTurn &turn) const;
		bool writes(PatternId id) const; // on its steps
		void toRoll(PatternId id) const; // the same strokes, bar after bar
		void write(const LiveTurn &turn, bool everyBar) const; // everyBar: as often as its steps come back in the roll
		SequencerData &data;
		LiveStrokes &strokes;
		EditHistory &history;
		struct Seen
		{
			unsigned stamp = 0, revision = 0; // of the turn, and of the score when it came
			bool kept = false;
		};
		std::array<Seen, NUM_MODULES> seen;
		const LiveTurn none{};
	};
}
