// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/Nose.h"
#include <cmath>
#include "core/engine/CoreConstants.hpp"
#include "core/player/voice/SingerAirways.h"

namespace instrument
{
	namespace
	{
		// Behind the nostrils that jet runs into the turbinates. An obstacle makes far more noise than a free jet (Shadle, "The
		// acoustics of fricative consonants", MIT, 1985); how much more is an estimate.
		constexpr double OBSTACLE = 10.0;
		constexpr double SLOWEST_HISS = 30.0; // Hz, under which the push is let go: a hiss moves no air in the end
	}

	void Nose::reset()
	{
		passages.reset();
		hiss.reset();
		push = 0.0;
		narrowed = 1.0;
	}

	void Nose::tune(int person, double sampleRate)
	{
		dt = 1.0 / sampleRate;
		nostrils = SingerAirways::get().nostrils(person);
		valve.tune(person);
		slim = SingerAirways::get().slimness();
		who = person;
		shaped = 0.0;
		shape();
	}

	void Nose::shape()
	{
		waited = 0;
		if (std::abs(narrowed - shaped) < 1e-3)
			return;
		shaped = narrowed;
		passages.tune(SingerAirways::get().nose(who, narrowed), 1.0 / dt);
	}

	void Nose::advance(double flow)
	{
		passages.advance(flow, push);
		narrowed = valve.narrowed(-flow);
		if (++waited >= SHAPE_SAMPLES)
			shape();
		const double area = narrowed * nostrils;
		push += dt * (OBSTACLE * hiss.next(flow, area, dt, slim) - 2.0 * PI * SLOWEST_HISS * push);
	}
}
