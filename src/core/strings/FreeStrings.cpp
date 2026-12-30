// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/strings/FreeStrings.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/ResonatorBank.h"
#include "core/piano/SoundboardConstants.hpp"
#include "core/bodies/topologies/StringTopology.h"

namespace instrument
{
	void FreeStrings::reset()
	{
		occupied.reset();
		first = piano::KEY_COUNT;
		modes.still(0, offset.back());
	}

	namespace
	{
		constexpr int STEP = 32;			  // samples
		constexpr double FOLLOW_SECONDS = 0.012; // as the knobs of a body (KnobGlide)
		constexpr double THERE = 1e-3;		  // of the way
	}

	void FreeStrings::configure(const NoteMap &map, double sampleRate, double amount)
	{
		const bool same = map.pianoKeys == scale && map.pianoLosses == losses && map.bodied() == carried && map.jawari.has_value() == wrapped
			&& dt == 1.0 / sampleRate && strength > 0.0 && amount > 0.0;
		wanted = amount;
		if (same && pegs == map.pegs)
			return;
		if (!same) // a body that changes while they ring only retunes them, a knob that turns only has them hold it more or less
		{
			reset();
			strength = amount;
		}
		scale = map.pianoKeys;
		losses = map.pianoLosses;
		carried = map.bodied();
		wrapped = map.jawari.has_value();
		dt = 1.0 / sampleRate;
		pegs = map.pegs;
		offset.fill(0);
		if (!scale)
			return;
		int count = 0;
		for (int k = 0; k < piano::KEY_COUNT; ++k)
		{
			const auto &wire = scale[k];
			const auto &response = wire.response;
			const double port = losses ? std::sqrt(2.0 * strength * (wrapped ? 1 : response.strings) * wire.tension / wire.length)
									   : std::sqrt(2.0 * strength * response.strings * response.sharedDecay / piano::BRIDGE_MOBILITY);
			const double peg = std::exp(static_cast<double>(pegs[k]));
			for (int n = 1; count < damper::PASSIVE_CAPACITY; ++n)
			{
				const double hz = StringTopology::partial(wire.firstHz, wire.inharmonicity, n);
				if (hz >= std::min(board::LIMIT_HZ, MODE_NYQUIST_RATIO * sampleRate))
					break;
				const double loss = losses ? losses[k].rate(hz) : response.decay - response.sharedDecay + n * n * response.quadraticDecay;
				const double radius = std::exp(-dt * loss);
				const double angle = 2.0 * PI * hz * peg * dt;
				modes.set(count++, radius * std::cos(angle), radius * std::sin(angle), n % 2 || carried ? port : -port);
			}
			offset[k + 1] = count;
			weights[k] = (offset[k + 1] - offset[k]) * port * port;
		}
	}

	void FreeStrings::lean()
	{
		const double share = 1.0 - std::exp(-STEP * dt / FOLLOW_SECONDS), before = strength;
		strength = std::abs(wanted - strength) < THERE * wanted ? wanted : strength + share * (wanted - strength);
		modes.lean(0, offset.back(), std::sqrt(strength / before));
		for (auto &weight : weights)
			weight *= strength / before;
	}

	void FreeStrings::occupy(ResonatorBank &bank)
	{
		const int key = bank.pianoKey();
		if (!scale || key < 0 || key >= piano::KEY_COUNT)
			return;
		occupied.set(key);
		// Transfer normalized motion once, before the next direct strike.
		for (int i = offset[key]; i < offset[key + 1]; ++i)
		{
			if (modes.x(i) != 0.0 || modes.v(i) != 0.0)
			{
				bank.acceptMotion(i - offset[key], modes.x(i), modes.v(i), dt);
				modes.still(i, 1);
			}
		}
	}

	void FreeStrings::advance(bool lifted, double &force, double &weight)
	{
		if (!scale)
			return;
		if (strength != wanted && --untilStep <= 0)
		{
			untilStep = STEP;
			lean();
		}
		const int start = lifted ? 0 : damper::LAST_DAMPED + 1 - piano::FIRST_NOTE;
		if (offset[first] < offset[start])
			modes.still(offset[first], offset[start] - offset[first]);
		first = start;
		for (int k = first; k < piano::KEY_COUNT; ++k)
		{
			if (occupied[k])
				continue;
			force += modes.advance(offset[k], offset[k + 1] - offset[k]);
			weight += weights[k];
		}
	}

	void FreeStrings::move(double distance)
	{
		for (int k = first; k < piano::KEY_COUNT; ++k)
			if (!occupied[k])
				modes.move(offset[k], offset[k + 1] - offset[k], distance);
		occupied.reset();
	}

	double FreeStrings::energy() const
	{
		return modes.energy(0, offset.back());
	}
}
