// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/DiceHand.h"
#include "core/LoopWatch.h"
#include "core/NoteDice.h"

namespace instrument
{
	// Dice that throw by themselves while the song plays: every few bars, never at each one. A turn draws
	// half of the tracks, each when its own loop turns, so that the others carry the music over. A roll that a hand wrote is never
	// touched. On the thread of the interface, window or not.
	class AutoDice
	{
	public:
		AutoDice(GrmMonolithAudioProcessor &owner, DiceHand &itsHand) : processor(owner), hand(itsHand) {}
		void advance();

	private:
		using Tracks = std::vector<int>;
		void start();
		void turn();
		void draw(const Tracks &tracks);
		Tracks thrown() const; // all that the dice of the sequencer would throw
		GrmMonolithAudioProcessor &processor;
		DiceHand &hand;
		LoopWatch bar;
		std::array<LoopWatch, SEQ_TRACKS> loops;
		unsigned session = 0;
		std::array<PatternId, SEQ_TRACKS> pending{};
		unsigned waiting = 0; // for their loop to turn, one bit each
		int bars = 0, next = 0, series = 0;
		bool running = false, sounded = false;
	};
}
