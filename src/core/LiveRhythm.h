// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/SeededChance.hpp"
#include "models/LiveStroke.hpp"
#include "models/SequencerGrid.hpp"
#include "models/StrokeSpot.hpp"
#include "models/WrittenStroke.hpp"

namespace instrument
{
	struct MusicalScale;

	// What a musician could play round what is written, each stroke with its rank: the energy says how far to go (LiveStrokes). The
	// score itself is never touched. Neither allocates nor waits.
	class LiveRhythm
	{
	public:
		// limit: where the loop ends, in steps.
		LiveRhythm(const SequencerGrid &itsGrid, double itsLimit, double secondsOfAStep, const SeededChance &itsIdea) : grid(itsGrid), limit(itsLimit), seconds(secondsOfAStep), idea(itsIdea) {}

		// The heads of one musician are one drum: their spots have the key that spotKey() gives.
		// fingers: they can roll on it.
		void drums(const WrittenSheet &written, const StrokeSpot *spots, int count, bool fingers, LivePlan &plan) const;
		// Passing notes in its silences: by degrees, towards the next one.
		void melody(const WrittenSheet &written, const MusicalScale &scale, int root, LivePlan &plan) const;

		static constexpr int spotKey(int module, int key) { return module * MIDI_KEY_COUNT + key; }

	private:
		double until(const WrittenSheet &written, double at) const;
		static float loudness(const WrittenSheet &written);

		const SequencerGrid grid;
		const double limit, seconds;
		const SeededChance idea;
	};
}
