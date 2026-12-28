// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <tuple>

namespace instrument
{
	enum DrawWhat { DrawAll, DrawRhythm, DrawPitches, DrawWhatCount }; // the rhythm alone leaves the notes, the notes alone leave the rhythm
	enum DrawBeside { DrawAnswers, DrawAlong, DrawBesideCount };	   // in the silences of the other track, or on its strokes

	// How the notes of a pattern are drawn at random.
	struct DrawRules
	{
		static constexpr int ALONE = -1;
		std::atomic<int> what{DrawAll}, track{ALONE}, beside{DrawAnswers}; // track: the one that is listened to
		std::atomic<bool> follow{false};								   // drawn again each time that one is (DrawPlan)
		std::atomic<bool> wave{false};									   // its intensity goes with the common wave (DiceWave)
		std::atomic<bool> joins{true};									   // the dice of the sequencer throw it, by hand or by themselves
		auto values() const { return std::make_tuple(what.load(), track.load(), beside.load(), follow.load(), wave.load(), joins.load()); }
		bool operator==(const DrawRules &other) const { return values() == other.values(); }
		DrawRules &operator=(const DrawRules &other)
		{
			std::tie(what, track, beside, follow, wave, joins) = other.values();
			return *this;
		}
		DrawRules() = default;
		DrawRules(const DrawRules &other) { *this = other; }
		bool follows(int other) const { return follow.load() && track.load() == other; }
	};
}
