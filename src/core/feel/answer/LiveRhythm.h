// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/dice/SeededChance.hpp"
#include "models/feel/HalfTime.hpp"
#include "models/feel/answer/LiveStroke.hpp"
#include "models/feel/RhythmLean.hpp"
#include "models/sequencer/SequencerGrid.hpp"
#include "models/feel/answer/StrokeSpot.hpp"
#include "models/feel/answer/WrittenStroke.hpp"

namespace instrument
{
	struct MusicalScale;

	// What a musician could play round what is written, each stroke with its rank: the energy says how far to go (LiveStrokes). The
	// score itself is never touched. Neither allocates nor waits.
	class LiveRhythm
	{
	public:
		// limit: where the loop ends, in steps. lean: the figure of another musician, that draws the strokes to it.
		LiveRhythm(const SequencerGrid &itsGrid, double itsLimit, double secondsOfAStep, const SeededChance &itsIdea, const RhythmLean *itsLean = nullptr) : grid(itsGrid), limit(itsLimit), seconds(secondsOfAStep), idea(itsIdea), lean(itsLean) {}

		// The heads of one musician are one drum: their spots have the key that spotKey() gives.
		// fingers: they can roll on it.
		void drums(const WrittenSheet &written, const StrokeSpot *spots, int count, bool fingers, LivePlan &plan) const;
		// The written rhythm twice in the time of one, bar after bar: what is missing from the score for that. Goes on top of drums().
		void twice(const WrittenSheet &written, LivePlan &plan) const;
		// The written strokes of a bar that half the speed leaves aside.
		static HalfTime half(const WrittenSheet &written, const SequencerGrid &grid, int module);
		// Passing notes in its silences: by degrees, towards the next one.
		void melody(const WrittenSheet &written, const MusicalScale &scale, int root, LivePlan &plan) const;

		static constexpr int spotKey(int module, int key) { return module * MIDI_KEY_COUNT + key; }

	private:
		double until(const WrittenSheet &written, double at) const;
		static float loudness(const WrittenSheet &written);

		const SequencerGrid grid;
		const double limit, seconds;
		const SeededChance idea;
		const RhythmLean *lean;
	};
}
