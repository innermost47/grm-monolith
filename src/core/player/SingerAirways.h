// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/AirwayModes.hpp"
#include "models/Singer.hpp"

namespace instrument
{
	// What does not move in a person's airways, solved once for all: the tubes under the glottis, the nose, and the mouth
	// at rest from which a moving one is followed.
	class SingerAirways
	{
	public:
		static const SingerAirways &get(); // solved at the first call: never from the audio thread
		const AirwayModes &lungs(int singer) const { return below[singer]; }
		const AirwayModes &nose(int singer) const { return nasal[singer]; }
		double nostrils(int singer) const { return valve[singer]; } // m^2, the narrow place of the nose
		double slimness() const { return slim; } // of that slit: its edge over a circle's of the same area
		const AirwayModes &rest(int singer) const { return mouth[singer]; }

	private:
		SingerAirways();
		AirwayModes below[SINGER_COUNT], nasal[SINGER_COUNT], mouth[SINGER_COUNT];
		double valve[SINGER_COUNT], slim = 1.0;
	};
}
