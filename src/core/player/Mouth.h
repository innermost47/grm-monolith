// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/winds/AirwayShape.hpp"
#include "models/winds/MouthBuild.hpp"
#include "models/winds/MouthGesture.hpp"

namespace instrument
{
	// The matter of a mouth: from where its organs stand, the airway they leave (see MouthAnatomy.hpp).
	class Mouth
	{
	public:
		static AirwayShape airway(int person, const MouthGesture &gesture);
		static AirwayShape airway(const MouthBuild &build, const MouthGesture &gesture); // of anyone
		// The same, its lips pressed on an instrument: sealed there, just behind them.
		static AirwayShape blowing(int person, const MouthGesture &gesture);
		static AirwayShape nose(int person, double narrowed = 1.0);
		static AirwayPockets pockets(int person, const MouthBuild &build); // beside their larynx
		// The same mouth, whose rounded lips come forward by themselves, and whose larynx is no longer asked to do it for them.
		static MouthGesture pouting(const MouthGesture &gesture);
		static double velarOpening(int person, const MouthGesture &gesture); // m^2
		// The gesture of a vowel or between two, 0..1 from a to u: how the sounds saved with a vowel knob are read.
		static MouthGesture vowel(double place);
	};
}
