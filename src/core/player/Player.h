// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/Larynx.h"
#include "core/player/Lungs.h"

namespace instrument
{
	// A person who plays: a build, and the organs that an instrument asks for. The lungs are theirs from one note to the
	// next, whatever they blow into.
	class Player
	{
	public:
		explicit Player(unsigned seed) : larynx(seed) {}
		// Someone takes their place, `air` in the lungs (share of the vital capacity).
		void arrive(int person, double air, double sampleRate);
		void breathe(Breathing habit) { lungs.setHabit(habit); }
		// The note begins: the throat starts afresh, the lungs keep what they have.
		void begin();
		// The mouth as it now stands.
		void shape(const AirwayModes &tract) { larynx.shape(tract); }
		// See Larynx. `breath` is counted against the least that makes a voice.
		void sing(double hz, double breath, double gap, double leak);
		void constrict(double rate, double apart) { larynx.constrict(rate, apart); }
		double sung(double bend, double support); // the flow into the mouth, m^3/s
		void rest() { lungs.rest(); }
		const Lungs &chest() const { return lungs; }

	private:
		int who = 0;
		double rate = 48000.0;
		Lungs lungs;
		Larynx larynx;
	};
}
