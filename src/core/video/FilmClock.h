// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <chrono>
#include <cstdint>

namespace instrument
{
	// Where the sound of a film is, at any moment between two blocks: what is seen then goes with it. The time of a film is that of its
	// sound: when the sound waits, the film waits.
	class FilmClock
	{
	public:
		void begin(double sampleRate); // while no sound passes
		void pass(int frames);		   // audio thread, as a block goes to the film
		double now() const;			   // s, from its first sound

	private:
		static double wall() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
		static constexpr double FOLLOWS = 0.02; // of its error, each block: a late block does not shake the pictures
		static constexpr double LOST = 0.1;		// s: the sound had stopped, and begins again there
		static constexpr double AHEAD = 1.5;	// blocks: how far it goes without news from the sound
		double rate = 48000.0;
		std::atomic<std::int64_t> heard{0};
		std::atomic<double> began{0.0}, longest{0.0}; // s: when its first sound would have passed; a block
	};
}
