// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "models/speech/MouthFlutter.hpp"

namespace instrument
{
	// A tip of a tongue, a palate that hangs, two lips held near enough for the breath to throw them open again and again. Nothing counts its beats:
	// it is a weight on a spring, shut by itself, opened by the air that heaps up behind it. Too little breath, or held too far, and it stays still.
	class Flutter
	{
	public:
		explicit Flutter(unsigned seed) : random(seed) {}
		void start() { way = {}; height = speed = 0.0; open = 1.0; busy = shut = false; }
		void hold(const MouthFlutter &asked); // once a millisecond
		bool moves() const { return busy; }
		int slice() const { return at; }
		double holds() const { return near; } // how much of that flesh is in the way, 0 to 1
		// One sample, between so many Pa behind and ahead: m^2, what it leaves open there.
		double next(double behind, double ahead, double dt);

	private:
		MouthFlutter way;
		std::minstd_rand random;
		std::normal_distribution<double> normal;
		double height = 0.0, speed = 0.0, away = 0.0, unlike = 1.0, near = 0.0; // m, m/s, m when nobody asks for it, how this beat differs from the others, how near it is held now
		double open = 1.0;										   // m^2, the last one
		int at = 38;
		bool busy = false, shut = false;
	};
}
