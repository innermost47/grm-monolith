// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/drones/DronePlay.hpp"

namespace instrument
{
	// Whoever holds the drones of one module: which of them are asked for, and which sound. Audio thread.
	class DroneHand
	{
	public:
		// A key of the keyboard: every drone that stands on it starts, or stops once they all sound. Those that did, one bit each.
		unsigned press(const DronePlay &play, int key);
		bool asked(int drone) const { return (wanted >> drone & 1u) != 0; }
		unsigned sounding() const { return now; } // one bit each
		void forget() { *this = {}; } // whatever sounded is gone already

		// Once in a while. `others`: somebody plays over them. strike(note, strength), lift(note).
		template <class Strike, class Lift>
		void follow(const DronePlay &play, bool others, double elapsed, Strike &&strike, Lift &&lift)
		{
			decide(play, others, elapsed);
			const auto before = held;
			now = 0;
			for (std::size_t d = 0; d < held.size(); ++d)
			{
				held[d] = asked(static_cast<int>(d)) && play.notes[d].there() ? play.notes[d].note : NONE;
				now |= held[d] != NONE ? 1u << d : 0u;
			}
			for (std::size_t d = 0; d < held.size(); ++d) // two drones may hold the same note
				if (first(before, d) && !holds(held, before[d]))
					lift(before[d]);
			for (std::size_t d = 0; d < held.size(); ++d)
				if (first(held, d) && !holds(before, held[d]))
					strike(held[d], play.strength);
		}

	private:
		static constexpr int NONE = -1;
		using Held = std::array<int, DronePlay::MOST>;
		static bool holds(const Held &notes, int note);
		static bool first(const Held &notes, std::size_t at); // of those that hold that note
		static constexpr Held nothing() { return {NONE, NONE, NONE, NONE}; }
		void decide(const DronePlay &play, bool others, double elapsed);
		Held held = nothing();
		unsigned wanted = 0, now = 0;
		bool entered = false;
		double alone = 0.0; // s
	};
}
