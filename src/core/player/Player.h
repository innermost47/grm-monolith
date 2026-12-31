// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/Embouchure.h"
#include "core/player/voice/Larynx.h"
#include "core/player/Lungs.h"
#include "core/player/speech/Speaker.h"
#include "models/winds/AirAsked.hpp"

namespace instrument
{
	// A person who plays: a build, and the organs that an instrument asks for. The lungs are theirs from one note to the
	// next, whatever they blow into.
	class Player
	{
	public:
		explicit Player(unsigned seed) : lungs(seed + 8), larynx(seed), nose(seed + 7), lips(seed + 9) {}
		// A note begins. The same person goes on with the air they have; someone else arrives with `air` in the lungs (share
		// of the vital capacity).
		void take(int person, double air, double sampleRate);
		void goOn() { lungs.hurry(); } // another note while the last one still sounds: only the breath is pushed again
		void slur()
		{
			if (!lungs.sniffing()) // the cheeks blow all the same
				lungs.hurry();
		}
		void let() { lungs.let(); } // the note is over: see Lungs
		void leave() { here = false; }
		void share(Chest &whose) { lungs.share(&whose); } // the air of a musician whose other notes are played elsewhere
		// Singers have no cheeks to blow with.
		void breathe(Breathing habit, const BarClock &clock = {}, bool withCheeks = true)
		{
			lungs.setHabit(habit, withCheeks);
			lungs.count(clock);
		}
		// See Larynx.
		void shape(const AirwayModes &tract, double velum = 0.0) { larynx.shape(tract, velum); }
		// See Larynx. `breath` is counted against the least that makes a voice.
		void sing(double hz, double breath, double gap, double leak, double size = 1.0);
		void lean(double more) { lungs.lean(more); } // see Lungs
		void constrict(double rate, double apart) { larynx.constrict(rate, apart); }
		double sung(double bend, double support); // the flow into the mouth, m^3/s
		// The same with a mouth that says words. `hold` and `length`: see Speaker.
		void say(Speaker &mouth, const ThroatHold &hold, double breath, double length);
		double said(Speaker &mouth, double bend, double support); // Pa, a metre away
		const HeadAirways &head() const { return larynx.above(); }
		// Blows into an instrument: `flow` (m^3/s) at `pressure` (Pa), what the note asks for.
		void blow(const AirAsked &note);
		void accompany(double times) { lungs.accompany(times); } // see Lungs; before blow()
		double blown(bool sniff = false); // the share of that pressure there is over this sample, none while breathing in; a `sniff` can be asked for
		// Buzzes on an instrument, lips sealed on it. See Embouchure; `pressure` in Pa.
		void press(const AirwayModes &sealedMouth) { lips.shape(sealedMouth); }
		void buzz(double hold, double size, double note, double pressure, double flow);
		void pinch(bool closed) { lips.shut(closed); } // the lips on a P, and off it
		void tongue() { lips.start(rate); } // cuts the breath: the lips begin again
		// Sings into that mouth at the same time: `strength` 0 leaves the glottis ajar, 1 shouts.
		void call(double hz, double strength);
		// The flow into the instrument (m^3/s), of which the lips feel the pressure for no flow and the impedance.
		double buzzed(double support, bool sniff, double beyond, double impedance);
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
		Embouchure lips;
		double shout = 0.0, cry = 0.0, shut = 0.0; // Pa above the mouth's; from 0 to 1, how loud that is; how far the tongue cuts the mouth off the throat
		bool sniffs = false;
	};
}
