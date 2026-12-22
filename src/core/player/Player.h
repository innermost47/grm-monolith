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
		explicit Player(unsigned seed) : lungs(seed + 8), larynx(seed), nose(seed + 7) {}
		// A note begins. The same person goes on with the air they have; someone else arrives with `air` in the lungs (share
		// of the vital capacity).
		void take(int person, double air, double sampleRate);
		void leave() { here = false; }
		// Singers have no cheeks to blow with.
		void breathe(Breathing habit, const BarClock &clock = {}, bool withCheeks = true)
		{
			lungs.setHabit(habit, withCheeks);
			lungs.count(clock);
		}
		// See Larynx.
		void shape(const AirwayModes &tract, double velum = 0.0) { larynx.shape(tract, velum); }
		// See Larynx. `breath` is counted against the least that makes a voice.
		void sing(double hz, double breath, double gap, double leak);
		void constrict(double rate, double apart) { larynx.constrict(rate, apart); }
		double sung(double bend, double support); // the flow into the mouth, m^3/s
		const HeadAirways &head() const { return larynx.above(); }
		// Blows into an instrument: `flow` (m^3/s) at `pressure` (Pa), what the note asks for.
		void blow(double pressure, double flow);
		double blown(bool sniff = false); // the share of that pressure there is over this sample, none while breathing in; a `sniff` can be asked for
		void rest(); // one sample between two notes
		double sniff() const; // Pa, of the nose of someone who blows
		const Lungs &chest() const { return lungs; }

	private:
		int who = 0;
		bool here = false;
		double rate = 48000.0, wantedPressure = 1.0, wantedFlow = 0.0;
		Lungs lungs;
		Larynx larynx;
		Nose nose; // of someone who blows; a singer's is behind the larynx
		bool sniffs = false;
	};
}
