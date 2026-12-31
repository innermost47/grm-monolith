// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <random>
#include "core/engine/CoreConstants.hpp"
#include "models/winds/ReedDesign.hpp"

namespace instrument
{
	// A blade that has a weight, over the slit it shuts: it follows the pressure up to its own resonance, late, and no further. In units of the
	// pressure that shuts it and of its opening at rest: y'' + wr/Q y' + wr^2 (y - 1 + (g - p)) = 0, u = zeta y sgn(g - p) sqrt|g - p|
	// (Maugeais & Dalmont, Acta Acustica 8, 60, 2024, after Wilson & Beavers).
	class CaneReed
	{
	public:
		CaneReed() : rng(EXCITER_NOISE_SEED + 6) {}
		void rest(const ReedDesign &design, double sampleRate); // still and open, held that way at once
		void hold(const ReedDesign &design, double sampleRate); // the lips go there
		// One sample at mouth pressure `g`, in a pipe whose pressure is p0 + k u: that flow.
		double next(double g, double p0, double k);
		double pressure() const { return p; }

	private:
		struct Held
		{
			double turn = 0.0, loss = 0.0, opening = 0.0, air = 0.0; // radians a sample, the same over Q, zeta
		};
		static Held read(const ReedDesign &design, double sampleRate);
		Held now, goal;
		double glide = 1.0, airKeep = 0.0, airGain = 1.0;
		double y = 1.0, speed = 0.0, p = 0.0, coloured = 0.0;
		std::minstd_rand rng;
		std::uniform_real_distribution<double> noise{-1.0, 1.0};
	};
}
