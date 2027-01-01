// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/Nerves.h"
#include <algorithm>
#include <cmath>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr double SCATTER = 0.15, SHORTEST = 0.3; // of an interval
		constexpr double UNEQUAL = 0.7, RATES = 0.15;	 // of the units, one against another
		constexpr double TWITCH = 24.0;					 // ms, to the top of one pull
		constexpr double COMMON = 0.022;				 // of the rate, how far the common command wanders (estimate)
		constexpr double ACTIVE = 0.5;					 // of the pitch against the tension: a string goes as its root
		constexpr double TWINS = 0.012;					 // how unlike the two folds of a person are (estimate)
		constexpr double HEART = 0.0022, HEART_AT = 120.0, HEART_LONG = 70.0, HEART_MEAN = 0.22; // of the pitch, ms, ms
		constexpr double EASING = 0.02; // of the way, each millisecond
		constexpr double SLOWEST = 780.0, FASTEST = 960.0; // ms between two beats
	}

	double Nerves::Command::next(double noise)
	{
		const double share = 2.0 * PI * hz / 1000.0;
		first += share * (noise - first);
		now += share * (first - now);
		return now / std::sqrt(0.25 * share);
	}

	void Nerves::prepare(Muscle &m, int units, double hz)
	{
		m.units = units;
		double all = 0.0;
		for (int i = 0; i < units; ++i)
		{
			m.size[i] = static_cast<float>(std::exp(UNEQUAL * normal()));
			m.interval[i] = static_cast<float>(1000.0 / (hz * std::exp(RATES * normal())));
			m.wait[i] = m.interval[i] * std::uniform_real_distribution<float>(0.0f, 1.0f)(random);
			all += m.size[i] / m.interval[i];
		}
		m.mean = all * TWITCH * TWITCH;
		// As if it had held for long already.
		const double keep = std::exp(-1.0 / TWITCH);
		m.force = m.mean;
		m.twitch = m.mean * (1.0 - keep) / keep;
		m.pull = 1.0;
	}

	void Nerves::step(Muscle &m, double drive)
	{
		const float pulse = static_cast<float>(drive);
		double fired = 0.0;
		for (int i = 0; i < m.units; ++i)
			if ((m.wait[i] -= pulse) <= 0.0f)
			{
				fired += m.size[i];
				m.wait[i] += m.interval[i] * static_cast<float>(std::max(SHORTEST, 1.0 + SCATTER * normal()));
			}
		// A pull rises and falls: t exp(-t / TWITCH).
		const double keep = std::exp(-1.0 / TWITCH);
		m.force = keep * (m.force + m.twitch);
		m.twitch = keep * m.twitch + fired;
		m.pull = m.force / m.mean;
	}

	void Nerves::start(double unsure)
	{
		wavers = unsure;
		ease = wanted;
		both = closing = {};
		pushing = {1.0};
		prepare(left, 150, 22.0);
		prepare(right, 150, 22.0);
		prepare(shut, 60, 22.0);
		prepare(belly, 200, 14.0);
		own = TWINS * normal();
		beat = std::uniform_real_distribution<double>(SLOWEST, FASTEST)(random);
		clock = beat * std::uniform_real_distribution<double>(0.0, 1.0)(random);
		tuned = 1.0;
		apart = own;
	}

	void Nerves::next()
	{
		ease += EASING * (wanted - ease);
		const double drive = 1.0 + COMMON * both.next(normal());
		step(left, drive);
		step(right, drive);
		step(shut, 1.0 + COMMON * closing.next(normal()));
		step(belly, 1.0 + COMMON * pushing.next(normal()));
		clock = clock + 1.0 >= beat ? 0.0 : clock + 1.0;
		const double after = (clock - HEART_AT) / HEART_LONG;
		tuned = std::pow(0.5 * (left.pull + right.pull), ACTIVE * wavers * ease) * (1.0 + ease * HEART * (std::exp(-after * after) - HEART_MEAN));
		apart = own + 0.5 * ACTIVE * wavers * ease * (left.pull - right.pull);
	}
}
