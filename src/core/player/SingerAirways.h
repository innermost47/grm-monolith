// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/player/VocalAnatomy.hpp"
#include "models/AirwayModes.hpp"
#include "models/BodyModuleParams.hpp"
#include "models/Singer.hpp"

namespace instrument
{
	// The airways of the three singers, solved once for all: the tract on every vowel and on the way from one to the
	// next, the mouth more or less open, and the tubes under the glottis.
	class SingerAirways
	{
	public:
		static const SingerAirways &get(); // solved at the first call: never from the audio thread
		// Vowel 0..1 from a to u. `stretch` lengthens the tract, 1 for the singer's own. On a note above the first
		// resonance of the vowel the mouth opens until it rings with the note, as singers do: Joliveau, Smith & Wolfe,
		// "Tuning of vocal tract resonance by sopranos", Nature 427, 2004.
		AirwayModes tract(int singer, double vowel, double note, double stretch = 1.0) const;
		const AirwayModes &lungs(int singer) const { return below[singer]; }
		static AirwayShape shape(int singer, double vowel, double mouth); // mouth 0..1, from the vowel's own to the widest

		// The overtone singer's: the tongue slides from i to u until the second resonance rings with that harmonic (Hz).
		AirwayModes overtone(int singer, double harmonic, double stretch = 1.0) const;
		// The mouth of a module: its vowel or its harmonic for a vocal tract, an open vowel in front of any other body.
		static AirwayModes mouth(const BodyModuleParams &module, double note);

	private:
		SingerAirways();
		static constexpr int TONGUES = 17;
		static constexpr int STEPS = 4, MOUTHS = 4; // shapes from one vowel to the next
		static constexpr int SHAPES = (anatomy::VOWELS - 1) * STEPS + 1;
		AirwayModes above[SINGER_COUNT][MOUTHS][SHAPES], below[SINGER_COUNT], tongue[SINGER_COUNT][TONGUES];
	};
}
