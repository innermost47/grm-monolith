// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/KeptPlaces.h"
#include <cmath>
#include "core/mix/MixerConstants.hpp"
#include "core/modules/ModulePower.hpp"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr const char *IDS[] = {mixer::GAIN_ID, "pan", "distance"};
		constexpr float SLIGHT = 1.0e-5f; // of its travel: what the host may round
		juce::String idOf(int module, int knob) { return juce::String(ParameterRegistry::modulePrefix(module)) + IDS[knob]; }
	}

	bool KeptPlaces::sounds(const State &state, int module)
	{
		const auto of = [&](const char *id) { return state.getRawParameterValue(juce::String(ParameterRegistry::modulePrefix(module)) + id)->load(); };
		return power::soundingBody(of(power::ID), juce::roundToInt(of("geom"))) != GEOM_OFF;
	}

	KeptPlaces::KeptPlaces(State &s, const KnobRests &rests) : state(s)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			for (int k = 0; k < KNOBS && sounds(state, m); ++k)
			{
				const auto *knob = state.getParameter(idOf(m, k));
				if (const float now = knob->getValue(); std::abs(now - knob->convertTo0to1(rests.of(idOf(m, k).toStdString()))) > SLIGHT)
					turned[static_cast<std::size_t>(m)][static_cast<std::size_t>(k)] = now;
			}
	}

	void KeptPlaces::restore() const
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			for (int k = 0; k < KNOBS && sounds(state, m); ++k)
				if (const auto &kept = turned[static_cast<std::size_t>(m)][static_cast<std::size_t>(k)])
					state.getParameter(idOf(m, k))->setValueNotifyingHost(*kept);
	}
}
