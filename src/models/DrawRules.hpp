// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>

namespace instrument
{
	enum DrawWhat { DrawAll, DrawRhythm, DrawPitches, DrawWhatCount }; // the rhythm alone leaves the notes, the notes alone leave the rhythm
	enum DrawBeside { DrawAnswers, DrawAlong, DrawBesideCount };	   // in the silences of the other track, or on its strokes

	// How the notes of a track are drawn at random.
	struct DrawRules
	{
		static constexpr int ALONE = -1;
		std::atomic<int> what{DrawAll}, track{ALONE}, beside{DrawAnswers}; // track: the one that is listened to
		std::atomic<bool> follow{false};								   // drawn again each time that one is (DrawPlan)
		std::atomic<bool> wave{false};									   // its intensity goes with the common wave (DiceWave)
		std::atomic<bool> joins{true};									   // the dice of the sequencer throw it, by hand or by themselves
		bool follows(int other) const { return follow.load() && track.load() == other; }
	};
}
