// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/AirwayLoad.h"
#include <algorithm>
#include <iterator>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		// The inertia of the resonances above the band, which no mode carries, against that of the others (estimate). Without
		// it nothing calms an air that a wide open glottis lets swing from one sample to the next.
		constexpr double UNSEEN = 0.08;
		constexpr double STEADY_HZ = 40.0; // what flows slower than that passes through still air
	}

	void AirwayLoad::reset()
	{
		std::fill(std::begin(state), std::end(state), 0.0);
		std::fill(std::begin(speed), std::end(speed), 0.0);
		previous = left = side = steady = steadyLeft = 0.0;
	}

	void AirwayLoad::tune(const AirwayModes &modes, double sampleRate)
	{
		const double h = 1.0 / sampleRate;
		half = 0.5 * h;
		follow = 2.0 * PI * STEADY_HZ * h;
		resistance = sideResistance = crossResistance = 0.0;
		count = 0;
		while (count < modes.count && modes.hz[count] < MODE_NYQUIST_RATIO * sampleRate)
		{
			const int k = count++;
			const double w = 2.0 * PI * modes.hz[k], turn = half * half * w * w;
			// The walls move around a stream that goes on: what it holds each resonance at moves with them, without a ring.
			const double lean = modes.glottis[k] / (w * w), leanAside = modes.velum[k] / (w * w);
			state[k] += (lean - held[k]) * steady - (leanAside - heldAside[k]) * steadyLeft;
			held[k] = lean;
			heldAside[k] = leanAside;
			inverse[k] = 1.0 / (1.0 + h * modes.decay[k] + turn);
			keep[k] = (1.0 - h * modes.decay[k] - turn) * inverse[k];
			spring[k] = h * w * w * inverse[k];
			gain[k] = modes.glottis[k];
			door[k] = modes.velum[k];
			out[k] = modes.radiated[k];
			resistance += half * gain[k] * gain[k] * inverse[k];
			sideResistance += half * door[k] * door[k] * inverse[k];
			crossResistance += half * gain[k] * door[k] * inverse[k];
		}
		unseen = UNSEEN * resistance;
		resistance += unseen;
	}

	double AirwayLoad::pressure()
	{
		double sum = 0.0;
		side = 0.0;
		for (int k = 0; k < count; ++k)
		{
			coming[k] = keep[k] * speed[k] - spring[k] * state[k] + half * (gain[k] * previous - door[k] * left) * inverse[k];
			sum += gain[k] * coming[k];
			side += door[k] * coming[k];
		}
		return sum - unseen * previous;
	}

	void AirwayLoad::advance(double flow, double leaving)
	{
		for (int k = 0; k < count; ++k)
		{
			const double next = coming[k] + half * (gain[k] * flow - door[k] * leaving) * inverse[k];
			state[k] += half * (speed[k] + next);
			speed[k] = next;
		}
		previous = flow;
		left = leaving;
		steady += follow * (flow - steady);
		steadyLeft += follow * (leaving - steadyLeft);
	}

	double AirwayLoad::radiated() const
	{
		double sum = 0.0;
		for (int k = 0; k < count; ++k)
			sum += out[k] * speed[k];
		return sum;
	}
}
