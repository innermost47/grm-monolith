// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/KnobGlide.h"
#include <cmath>
#include "core/GestureTargets.h"

namespace instrument
{
	namespace
	{
		constexpr double TIME_CONSTANT = 0.012; // s, about the pace at which the solver answers
		constexpr float ARRIVED = 2e-5f;		 // of the travel
	}

	KnobGlide::KnobGlide()
	{
		GestureTargets::value(LfoPitch, 0.0f); // the table of the knobs is built here, never on the audio thread
	}

	KnobGlide::Travels KnobGlide::read(const BodyModuleParams &settings)
	{
		Travels travels{};
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			if (GestureTargets::isKnob(t))
				travels[static_cast<std::size_t>(t)] = GestureTargets::read(t, settings);
		return travels;
	}

	bool KnobGlide::land(const BodyModuleParams &settings)
	{
		const auto before = now;
		now = goal = read(settings);
		moving = false;
		return before != now;
	}

	void KnobGlide::aim(const BodyModuleParams &settings)
	{
		goal = read(settings);
		moving = now != goal;
	}

	bool KnobGlide::advance(double seconds)
	{
		if (!moving)
			return false;
		const auto share = static_cast<float>(1.0 - std::exp(-seconds / TIME_CONSTANT));
		bool body = false;
		moving = false;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
		{
			auto &at = now[static_cast<std::size_t>(t)];
			const float to = goal[static_cast<std::size_t>(t)];
			if (at == to)
				continue;
			body |= GestureTargets::shapesBody(t);
			at = std::abs(to - at) < ARRIVED ? to : at + share * (to - at);
			moving |= at != to;
		}
		return body;
	}

	void KnobGlide::apply(BodyModuleParams &params) const
	{
		if (!moving)
			return;
		for (int t = LfoNone + 1; t < LfoRateBase; ++t)
			if (const auto i = static_cast<std::size_t>(t); now[i] != goal[i])
				GestureTargets::write(t, now[i], params);
	}
}
