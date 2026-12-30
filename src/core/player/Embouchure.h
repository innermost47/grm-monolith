// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/AirwayLoad.h"
#include "core/player/Ear.h"
#include "core/player/voice/Turbulence.h"
#include "core/player/voice/VocalFolds.h"
#include "models/winds/LipHold.hpp"

namespace instrument
{
	// Two lips closing a mouth on an instrument. The breath pushes them apart, their tension and the draught bring them back:
	// they buzz alone, and the air of the mouth on one side, that of the instrument on the other, lean on them. The player
	// presses them until the note takes the air it should, and tightens them by ear.
	class Embouchure
	{
	public:
		explicit Embouchure(unsigned seed);
		void start(double sampleRate); // a new note, from lips at rest
		// The air of the mouth, sealed at the lips: its second door (AirwayModes::velum) is there.
		void shape(const AirwayModes &sealed) { mouth.tune(sealed, 1.0 / dt); }
		// Lips of that size (see sizeAt) held for `hold` (Hz) that reach for `note`, letting `flow` through (m^3/s, mean).
		void buzz(double hold, double large, double note, double flow);
		// The lips pressed together while the cheeks swell behind them; let go, they burst into the instrument.
		void shut(bool closed);
		bool closed() const { return pinched; }
		static double sizeAt(double drone); // of the lips that note asks for, against those of a deep drone

		double throatPressure();								   // Pa over the breath's, at the back of the mouth, for no flow
		double throatImpedance() const { return mouth.impedance(); }
		// `breath` in the mouth (Pa), the flow the throat sends, and the instrument: its pressure for no flow (Pa) and its
		// impedance. Returns the flow through the lips, m^3/s.
		double next(double breath, double throat, double beyond, double impedance);
		double opening() const { return lips.area(); } // m^2

	private:
		void grip(); // takes the lips as the note and the gesture ask
		double dt = 1.0 / 48000.0;
		AirwayLoad mouth;
		VocalFolds lips;
		const LipHold *way;
		Ear ear;
		Turbulence hiss;
		double held = 0.0, wanted = 0.0, size = 1.0;
		double tension = 1.0, apart = 0.0; // of their springs; half the gap at rest, negative when pressed (m)
		double asked = 0.0, taken = 0.0, flow = 0.0; // m^3/s
		double speed = 0.0; // m/s, of the air between them
		double age = 0.0;
		double swollen = 0.0, pushed = 0.0; // what the cheeks hold, and what the belly adds, in breaths of the note
		double before = 0.0; // where the lips were before they shut (m)
		bool pinched = false, bursting = false;
	};
}
