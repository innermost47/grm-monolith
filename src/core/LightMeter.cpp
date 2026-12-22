// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/LightMeter.h"
#include <algorithm>
#include <cmath>

namespace instrument
{
	namespace
	{
		constexpr double PICTURES_PER_SECOND = 60.0;
		constexpr double LOUDNESS_SECONDS = 0.03; // over which the level of a module is taken: a few periods of its low notes
	}

	void LightMeter::reset()
	{
		std::fill_n(power, NUM_MODULES, 0.0);
		picture() = {};
		at = 0;
	}

	void LightMeter::advance(int samples, const double (&sent)[NUM_MODULES])
	{
		if (samples <= 0)
			return;
		const double share = -std::expm1(-samples / (LOUDNESS_SECONDS * rate));
		for (int m = 0; m < NUM_MODULES; ++m)
			power[m] += share * (sent[m] / samples - power[m]);
		// A long block owes one picture at most.
		owed = std::min(owed + samples * PICTURES_PER_SECOND * SLOTS / rate, static_cast<double>(SLOTS));
	}

	void LightMeter::step()
	{
		owed -= 1.0;
		if (++at < SLOTS)
			return;
		at = 0;
		publish();
	}

	// The modes say how a module's sound is shared between the pitches, its output says how loud it is.
	void LightMeter::publish()
	{
		auto &seen = picture();
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &module = seen.modules[static_cast<std::size_t>(m)];
			double sum = 0.0;
			for (const auto &pitch : module.pitches)
				sum += pitch.power;
			const auto scale = static_cast<float>(sum > 0.0 && std::isfinite(sum) ? power[m] / sum : 0.0);
			for (auto &pitch : module.pitches)
			{
				pitch.power *= scale;
				pitch.loudest *= scale;
			}
			module.strokes = counted[m];
		}
		exchange.publish();
		picture() = {};
	}
}
