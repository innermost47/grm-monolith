// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/NoteFades.h"
#include <algorithm>
#include "core/engine/KeyboardVoices.h"
#include "core/tuning/Tuning.h"
#include "core/bodies/topologies/TopologyRegistry.h"
#include "models/bodies/ExciterType.hpp"

namespace instrument
{
	void NoteFades::solve(const Model &model, double sampleRate, SolvedBodies &bodies)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			auto &body = bodies.modules[m] = model.modules[m];
			auto &fades = bodies.fades[static_cast<std::size_t>(m)];
			fades.fill({});
			const auto *topology = TopologyRegistry::forGeometry(body.geom);
			const auto groups = [&]
			{
				for (int key = 0; key < MIDI_KEY_COUNT; ++key)
					fades[static_cast<std::size_t>(key)].group = KeyboardVoices::groupOf(model, m, key, true);
			};
			if (topology == nullptr || drivesHeldNote(body.exciter))
			{
				groups();
				continue;
			}
			const double loss = body.loss;
			const auto rate = [&](int key, double times)
			{
				body.loss = loss * times;
				bank.setup(body, Tuning::noteFrequency(model.temperaments[m].note(key)), sampleRate, false, &model.noteMaps[m]);
				body.loss = loss;
				return static_cast<float>(bank.getLowestFade(model.noteMaps[m].board()));
			};
			const auto fade = [&](int key)
			{
				const float now = rate(key, 1.0);
				return NoteFade{now, rate(key, 2.0) - now};
			};
			if (body.keytrack && topology->followsNote())
				for (int key = 0; key < MIDI_KEY_COUNT; ++key)
					fades[static_cast<std::size_t>(key)] = fade(key);
			else
				fades.fill(fade(SEQ_DEFAULT_NOTES[m]));
			groups();
		}
	}
}
