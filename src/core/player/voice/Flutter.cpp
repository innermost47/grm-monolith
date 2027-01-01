// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/voice/Flutter.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		// Alveolar trills beat 18 to 40 times a second, most often 28, two or three times in a word (arXiv 2609.17424), and hardly change whatever the
		// breath; the air never stops, it goes round the tongue by its sides (Elie & Laprie, JASA 142, 2017). It goes on because the walls of the mouth
		// yield: the air heaps up behind it a little late (McGowan, JASA 91, 1992). What the tip weighs, how wide it is and how it dies away were not
		// to be found: estimates, for a beat of two to four millimetres whoever sings, softly or loudly.
		constexpr double WEIGHT = 1e-3, WIDE = 0.0105, FACE = 1e-4; // kg, m, m^2 that the air pushes
		constexpr double DAMPING = 0.016, AGAINST = 0.3;		   // free, and pressed on the palate (estimates)
		constexpr double ALONE = 0.7;							   // of the beats that are heard: the air heaped up is a spring too, without it, it is slower
		constexpr double SWING = 0.004, LED = 1.5;				   // m, as far as it swings by itself; beyond, and on its way, its muscles carry it (estimates)
		constexpr double PALATE = 3.3;							   // of the spring: what it meets there gives way too (estimate)
		constexpr double SIDES = 1.8e-7;						   // m^2, what the air still finds (estimate)
		constexpr double AWAY = 0.006;							   // m, of an organ that waits: out of its way (estimate)
		constexpr double HELD = 0.006, GONE = 1e-4;				   // s: no muscle jumps (estimate); then it is not there any more
		constexpr double SCATTER = 0.12;						   // no two beats are alike: of the periods of real ones (estimate)
	}

	void Flutter::hold(const MouthFlutter &asked)
	{
		if (!busy && asked.near > 0.0)
		{
			near = speed = 0.0;
			height = AWAY * asked.size;
			at = static_cast<int>(asked.place);
		}
		busy = asked.near > 0.0 || (busy && near > GONE);
		away = AWAY * asked.size;
		way = asked;
	}

	double Flutter::next(double behind, double ahead, double dt)
	{
		near += dt / HELD * (way.near - near);
		const double size = way.size, weight = WEIGHT * size * size * size, pace = 2.0 * PI * ALONE * way.hz * unlike, spring = weight * pace * pace;
		const double rest = size * way.rest + (1.0 - near) * away;
		const double push = near * FACE * size * size * (behind - ahead);
		const double inside = std::min(0.0, height), carried = LED * std::max(1.0 - near, std::clamp(height / (SWING * size) - 1.0, 0.0, 1.0));
		const double damping = 2.0 * ((height < 0.0 ? AGAINST : DAMPING) + carried) * weight * pace;
		speed += dt / weight * (push - damping * speed - spring * (height - rest) - PALATE * spring * inside);
		height = std::min(height + dt * speed, 2.0 * away);
		if (const bool now = height < 0.0; now != shut)
		{
			shut = now;
			if (shut)
				unlike = std::exp(SCATTER * std::clamp(normal(random), -2.0, 2.0));
		}
		return open = WIDE * size * std::max(0.0, height) + SIDES * size * size;
	}
}
