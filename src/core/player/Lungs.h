// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/Breathing.hpp"
#include "models/Physique.hpp"

namespace instrument
{
	// The air of one player. It is spent by whatever they blow, the push weakens as it runs out, and they breathe in when
	// it no longer holds the note, or through the nose while their cheeks go on.
	class Lungs
	{
	public:
		// `share` of the vital capacity: a section does not breathe in all together.
		void fill(const Physique &physique, double share, double sampleRate);
		void setHabit(Breathing breathing) { habit = breathing; }
		void aim(double pressure); // Pa, what the note asks for
		void hurry(); // a new note cuts a breath short once there is air enough
		double push(bool ready); // Pa over this sample, negative while breathing in, held back until the throat is `ready`
		void spend(double flow); // m^3/s over this sample, negative inwards
		void rest(); // one sample with nothing to play
		bool inhaling() const { return breathingIn; }
		bool sniffing() const { return breathingIn && habit == CircularBreath; } // through the nose, the cheeks blow
		double air() const { return volume / capacity; }

	private:
		double strongest() const;
		Breathing habit = EndlessBreath;
		double dt = 1.0 / 48000.0;
		double capacity = 1.0, volume = 1.0, weak = 0.0, strong = 0.0;
		double wanted = 0.0, pressure = 0.0, cheeks = 0.0;
		bool breathingIn = false;
	};
}
