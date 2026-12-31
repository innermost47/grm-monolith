// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/exciters/CaneReed.h"
#include <algorithm>
#include <cmath>
#include "core/winds/ReedConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double FASTEST = 1.0; // radians a sample: past it, a step no longer follows a swing
	}

	CaneReed::Held CaneReed::read(const ReedDesign &design, double sampleRate)
	{
		const double turn = std::min(2.0 * PI * design.resonance / sampleRate, FASTEST);
		return {turn, turn / design.ring, design.opening, design.air};
	}

	void CaneReed::rest(const ReedDesign &design, double sampleRate)
	{
		now = goal = read(design, sampleRate);
		glide = 1.0 - std::exp(-1.0 / (reeds::GLIDE * sampleRate));
		airKeep = std::exp(-2.0 * PI * std::min(reeds::AIR_HZ / sampleRate, 0.5));
		airGain = std::sqrt((1.0 + airKeep) / (1.0 - airKeep)) * (1.0 - airKeep);
		y = 1.0;
		speed = p = coloured = 0.0;
	}

	void CaneReed::hold(const ReedDesign &design, double sampleRate) { goal = read(design, sampleRate); }

	double CaneReed::next(double g, double p0, double k)
	{
		now.turn += glide * (goal.turn - now.turn);
		now.loss += glide * (goal.loss - now.loss);
		now.opening += glide * (goal.opening - now.opening);
		now.air += glide * (goal.air - now.air);
		// The blade is where the last sample left it: the flow is the root of a square. d + K sgn(d) sqrt|d| = g - p0, d the drop across it.
		const double slit = now.opening * std::max(y, 0.0), drop = g - p0, load = k * slit;
		const double root = 0.5 * (std::sqrt(load * load + 4.0 * std::abs(drop)) - load);
		const double across = std::copysign(root * root, drop);
		coloured = airKeep * coloured + airGain * noise(rng);
		const double flow = slit * std::copysign(root, drop) + now.air * slit * root * root * coloured; // its turbulence goes as the square of its speed
		p = p0 + k * flow;
		speed = (speed + now.turn * now.turn * (1.0 - across - y)) / (1.0 + now.loss);
		y += speed;
		return flow;
	}
}
