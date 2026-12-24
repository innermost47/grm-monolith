// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/DiceWave.h"
#include "core/LoopWatch.h"
#include "core/NoteDice.h"

namespace instrument
{
	// Dice that throw by themselves while the song plays: every few bars, never at each one. A turn takes the wave one notch on and draws
	// half of the tracks that ride it, each when its own loop turns, so that the others carry the music over; all of them where a new wave
	// starts. The other tracks are heard and never touched. On the thread of the interface, window or not.
	class AutoDice
	{
	public:
		AutoDice(GrmMonolithAudioProcessor &owner, DiceWave &itsWave) : processor(owner), wave(itsWave) {}
		void advance();

	private:
		using Tracks = std::vector<int>;
		void start();
		void turn();
		void draw(const Tracks &tracks);
		Tracks riders() const;
		GrmMonolithAudioProcessor &processor;
		DiceWave &wave;
		LoopWatch bar;
		std::array<LoopWatch, SEQ_TRACKS> loops;
		unsigned waiting = 0; // for their loop to turn, one bit each
		int bars = 0, next = 0, series = 0;
		bool running = false, sounded = false;
	};
}
