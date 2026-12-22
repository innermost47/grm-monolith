// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/AirwayLoad.h"
#include <algorithm>
#include <iterator>
#include "core/CoreConstants.hpp"

namespace instrument
{
	void AirwayLoad::reset()
	{
		std::fill(std::begin(state), std::end(state), 0.0);
		std::fill(std::begin(speed), std::end(speed), 0.0);
		previous = 0.0;
	}

	void AirwayLoad::tune(const AirwayModes &modes, double sampleRate)
	{
		const double h = 1.0 / sampleRate;
		half = 0.5 * h;
		resistance = 0.0;
		count = 0;
		while (count < modes.count && modes.hz[count] < MODE_NYQUIST_RATIO * sampleRate)
		{
			const int k = count++;
			const double w = 2.0 * PI * modes.hz[k], turn = half * half * w * w;
			inverse[k] = 1.0 / (1.0 + h * modes.decay[k] + turn);
			keep[k] = (1.0 - h * modes.decay[k] - turn) * inverse[k];
			spring[k] = h * w * w * inverse[k];
			gain[k] = modes.glottis[k];
			resistance += half * gain[k] * gain[k] * inverse[k];
		}
	}

	double AirwayLoad::pressure()
	{
		double sum = 0.0;
		for (int k = 0; k < count; ++k)
		{
			coming[k] = keep[k] * speed[k] - spring[k] * state[k] + half * gain[k] * inverse[k] * previous;
			sum += gain[k] * coming[k];
		}
		return sum;
	}

	void AirwayLoad::advance(double flow)
	{
		for (int k = 0; k < count; ++k)
		{
			const double next = coming[k] + half * gain[k] * inverse[k] * flow;
			state[k] += half * (speed[k] + next);
			speed[k] = next;
		}
		previous = flow;
	}
}
