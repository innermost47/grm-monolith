// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <limits>
#include "models/bodies/BodyModuleParams.hpp"
#include "models/rolls/Phrase.hpp"
#include "models/winds/AirAsked.hpp"
#include "models/winds/AirLine.hpp"

namespace instrument
{
	// Plays a phrase with the lungs of the engine and without its sound, to see where the air goes. Those who blow a flute or a
	// reed: what each note asks of them is what the voice asks (Flutes, Reeds). Never on the audio thread.
	class AirForecast
	{
	public:
		static bool knows(const BodyModuleParams &sound);

		// `bar`: quarters in one. `seconds`: of a quarter.
		AirForecast(const Phrase &music, const BodyModuleParams &sound, double bar, double seconds);

		AirLine read() const;
		// Where they first stop to breathe by themselves, from the beginning and over the seam of the loop; infinity when they never do.
		// Counted as it is played: past the end of the loop, the second time round.
		double firstGasp() const;

	private:
		template <class Each>
		void play(double until, Each each) const; // each(elapsed, air, gasping), until it answers false
		BodyModuleParams soundAt(double position) const; // with the curves of the knobs
		AirAsked asked(const PhraseNote &note, double position, const BodyModuleParams &heard) const;
		double secondTurn() const { return phrase.loopEnd + (phrase.loopEnd - phrase.loopStart); }

		static constexpr double RATE = 400.0; // Hz: the chest changes its pressure in a few of these
		static constexpr int LOOK = 8;		  // of these, between two looks at the hand

		const Phrase &phrase;
		const BodyModuleParams &params;
		double barQuarters, secondsPerQuarter;
		bool moved = false; // a curve holds one of its knobs
	};
}
