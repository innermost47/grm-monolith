// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>
#include <random>

namespace instrument
{
	// The strength a player really gives, against the one they mean. Sure of itself when it plays loud, a hand that hardly dares never
	// strikes twice the same, and the breath or the arm that holds a soft note looks for its strength. Only the gesture hesitates:
	// what the body makes of it is its own business.
	class HesitantHand
	{
	public:
		// `occasion` names the stroke: the same one, at the same place of the same music, always falls the same.
		void strike(double meant, double amount, std::uint64_t occasion);
		void hold(double meant, double amount, double seconds); // some time later
		double struck() const { return blow; } // times the strength that was meant, for the stroke
		double held() const { return push; }   // the same for what goes on: a breath, a bow

		static double unsure(double meant); // 0 for a firm hand, 1 for the softest
		// `ppq`: where the music is, negative while it is stopped: only the strokes before it tell one from the next.
		static std::uint64_t occasion(int key, int module, double ppq, std::uint64_t strokes);

	private:
		std::minstd_rand random;
		std::normal_distribution<double> gauss;
		double blow = 1.0, push = 1.0;
		double wander = 0.0, drift = 0.0; // where the strength goes, and where it is: a limb has a weight
		double phase = 0.0;
	};
}
