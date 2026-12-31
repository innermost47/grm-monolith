// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayModes.hpp"
#include "models/winds/AirwayShape.hpp"
#include "models/bodies/BodyModuleParams.hpp"

namespace instrument
{
	// The muscles that hold a mouth, and the ear that guides them. The organs go where the player asks at the speed of
	// flesh, and the air is solved again whenever they move. On a note above the first resonance the mouth opens until it
	// rings with the note, as singers do: Joliveau, Smith & Wolfe, "Tuning of vocal tract resonance by sopranos", Nature 427,
	// 2004. An overtone singer slides the tongue until the second resonance rings with the wanted harmonic.
	class Articulators
	{
	public:
		// The mouth of this module on that note (Hz), at once for a new note, or `seconds` later.
		const AirwayModes &place(const BodyModuleParams &module, double note);
		const AirwayModes &move(const BodyModuleParams &module, double note, double seconds);
		const AirwayModes *air() const { return who < 0 ? nullptr : &heard; }
		const MouthGesture &stands() const { return now; }
		double opening() const { return velar; } // m^2, of the soft palate
		unsigned moves() const { return count; } // how many times the air was solved
		static AirwayModes settled(const BodyModuleParams &module, double note);

	private:
		MouthGesture asked(const BodyModuleParams &module, double note);
		MouthGesture opened(const MouthGesture &gesture, double wanted) const;
		MouthGesture focused(double harmonic, double ring) const;
		void solve(const BodyModuleParams &module);

		AirwayShape shape(const MouthGesture &gesture) const;

		int who = -1;
		bool pressed = false; // on an instrument
		unsigned count = 0;
		double lengthened = 1.0, longNow = 1.0, velar = 0.0, waited = 0.0;
		// What the last answer was worked out from.
		MouthGesture knobs, target, now;
		double askedNote = 0.0, askedHarmonic = 0.0;
		AirwayModes own, heard; // for a mouth of the usual length, and for this one
	};
}
