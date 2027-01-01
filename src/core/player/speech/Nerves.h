// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <random>

namespace instrument
{
	// What holds a muscle still: nothing. Some hundred motor units, each a small pull of its own size that fires when it pleases, some twenty
	// times a second; what a fold feels is their sum. Titze, "A model for neurologic sources of aperiodicity in vocal fold vibration", JSHR 34, 1991.
	// One command comes down for all of them and wanders slowly (De Luca & Erim, "Common drive of motor units", Trends in Neurosciences 17, 1994).
	// A heart beats under the voice (Orlikoff & Baken, JSHR 32, 1989).
	class Nerves
	{
	public:
		explicit Nerves(unsigned seed) : random(seed) {}
		void start(double unsure); // 1: a grown-up who speaks at ease
		void calm(double share) { wanted = share; } // of all this, what is left: 1 as they are, 0 a machine
		void next(); // a millisecond
		// Each around one: the pitch of both folds, the pull that shuts them, the breath. `unlike`: how much tighter one is than the other.
		double pitch() const { return tuned; }
		double grip() const { return std::pow(shut.pull, ease); }
		double breath() const { return std::pow(belly.pull, ease); }
		double unlike() const { return apart; }

	private:
		static constexpr int MOST_UNITS = 200;
		struct Command // slow wandering, of size one
		{
			double hz = 1.6, first = 0.0, now = 0.0;
			double next(double noise);
		};
		struct Muscle
		{
			int units = 0;
			double mean = 1.0, twitch = 0.0, force = 0.0, pull = 1.0;
			float size[MOST_UNITS] = {}, interval[MOST_UNITS] = {}, wait[MOST_UNITS] = {}; // -, ms, ms
		};
		void prepare(Muscle &muscle, int units, double hz);
		void step(Muscle &muscle, double drive);
		double normal() { return gauss(random); }
		std::minstd_rand random;
		std::normal_distribution<double> gauss;
		Command both, closing, pushing;
		Muscle left, right, shut, belly;
		double wanted = 1.0, ease = 1.0; // it changes little by little
		double wavers = 1.0, own = 0.0, clock = 0.0, beat = 850.0, tuned = 1.0, apart = 0.0;
	};
}
