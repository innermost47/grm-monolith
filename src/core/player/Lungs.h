// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/BreathConstants.hpp"
#include "core/player/ChestMuscles.h"
#include "core/player/NasalValve.h"
#include "models/BarClock.hpp"
#include "models/Breathing.hpp"

namespace instrument
{
	// The air of one player. It is spent by whatever they blow, the push weakens as it runs out, and they breathe in when
	// it no longer holds the note, or with the music: through the nose while their cheeks go on or, for a singer, who has
	// no cheeks to blow with, in a short silence.
	class Lungs
	{
	public:
		// `share` of the vital capacity: a section does not breathe in all together.
		void fill(int person, double share, double sampleRate);
		void setHabit(Breathing breathing, bool withCheeks) { habit = breathing; cheeked = withCheeks; }
		void count(const BarClock &clock); // when the next breath in time is due
		void aim(double pressure); // Pa, what the note asks for
		void hurry(); // a new note cuts a breath short once there is air enough
		double push(bool ready); // Pa over this sample, negative while breathing in, held back until the throat is `ready`
		void sniff(bool wanted) { asked = wanted; } // now, whatever the lungs and the music say
		void spend(double flow); // m^3/s over this sample, negative inwards; the cheeks give it while the nose draws
		void rest(); // one sample with nothing to play
		bool inhaling() const { return breathingIn; }
		bool sniffing() const { return asked || (breathingIn && habit == CircularBreath && cheeked); } // through the nose, the cheeks blow
		double drawn() const { return through; } // m^3/s, by that nose
		static double gasp(double pull); // m^3/s, what Pa draw through an open mouth
		double pulling(double effort) const; // Pa, by the diaphragm
		double air() const { return volume / capacity; }

	private:
		bool due() const;
		bool satisfied() const;
		Breathing habit = EndlessBreath;
		double dt = 1.0 / 48000.0;
		double capacity = 1.0, volume = 1.0; // m^3
		ChestMuscles muscles;
		NasalValve nose;
		double wanted = 0.0, pressure = 0.0, pull = 0.0; // Pa
		double through = 0.0; // m^3/s, the nose
		double cheeks = breath::CHEEKS; // m^3
		double spending = 1e-4; // m^3/s, lately
		double drawing = 1e-3; // m^3/s, through the throat, in the last breaths
		double wait = 0.0, left = 0.0; // s, to the beat the next breath ends on, and of this one
		bool timed = false, inTime = false, cheeked = true, breathingIn = false, asked = false;
	};
}
