// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/bodies/DrivePoint.hpp"
#include "models/piano/HammerSpec.hpp"

namespace instrument
{
	// A free mass in unilateral contact with the moving surface it strikes: a felt hammer, or a hand.
	class FeltHammer
	{
	public:
		void strike(const HammerSpec &felt, int strings, double speed, double sampleRate);
		double next(const DrivePoint &point);
		void stop() { active = false; }
		bool isActive() const { return active; }
		double speed() const { return velocity; }
		double compressionMm() const { return compression; }

	private:
		double law(double depth) const;
		HammerSpec spec;
		double dt = 0.0, port = 1.0, velocity = 0.0, position = 0.0;
		double compression = 0.0, previousPower = 0.0, memory = 0.0;
		double pole = 0.0, rampWeight = 0.0;
		bool active = false, first = false;
	};
}
