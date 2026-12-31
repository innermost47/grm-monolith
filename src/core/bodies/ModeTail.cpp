// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/bodies/ModeTail.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		// s, on top of what the pipe loses. The same fingers play F4, F5 and F6: the pipe is still there, and a slurred leap is over in a few tens of ms
		// (Almeida, Chow, Smith & Wolfe, JASA 126, 2009; estimate).
		constexpr double DIES = 0.05;
		constexpr double FORGOTTEN = 14.0; // times that: under a millionth
	}

	void ModeTail::clear()
	{
		count = samples = 0;
		toEar = toPlayer = toWall = 0.0;
	}

	void ModeTail::take(const Left &mode, double step)
	{
		if (count == CAPACITY) // the oldest have all but died
		{
			for (double *each : {a1, a2, now, before, ear, player, wall})
				std::copy(each + BATCH, each + CAPACITY, each);
			count -= BATCH;
		}
		const double keep = std::exp(-step / DIES);
		a1[count] = keep * mode.a1;
		a2[count] = keep * keep * mode.a2;
		now[count] = mode.now;
		before[count] = mode.before;
		ear[count] = mode.heard / step;
		player[count] = mode.felt / step;
		wall[count] = mode.squeezed;
		toPlayer += player[count] * (a1[count] * mode.now - a2[count] * mode.before - mode.now); // the player leans on what is about to come
		toWall += wall[count] * mode.now;
		++count;
		samples = static_cast<int>(FORGOTTEN * DIES / step);
	}

	void ModeTail::step()
	{
		if (count == 0)
			return;
		if (--samples <= 0)
		{
			clear();
			return;
		}
		double heard = 0.0, felt = 0.0, squeezed = 0.0;
		for (int k = 0; k < count; ++k)
		{
			const double next = a1[k] * now[k] - a2[k] * before[k], way = next - now[k];
			before[k] = now[k];
			now[k] = next;
			heard += ear[k] * way;
			felt += player[k] * (a1[k] * next - a2[k] * before[k] - next);
			squeezed += wall[k] * next;
		}
		toEar = heard;
		toPlayer = felt;
		toWall = squeezed;
	}
}
