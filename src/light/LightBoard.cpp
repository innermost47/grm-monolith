// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "light/LightBoard.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/topologies/TopologyRegistry.h"

namespace instrument::light
{
	namespace
	{
		constexpr float DARK_DB = -78.0f, FULL_DB = -24.0f; // of the output, a note at full velocity staying under the compressor
		constexpr int MAX_RANK = 1 << 30;
		constexpr float REST_RANGE_DB = 40.0f;				// under the strongest mode of a body at rest
	}

	LightBoard::LightBoard()
	{
		for (auto &module : modules)
			module.ages.fill(-1.0);
	}

	float LightBoard::levelOf(float power)
	{
		return power <= 0.0f ? 0.0f : std::clamp((10.0f * std::log10(power) - DARK_DB) / (FULL_DB - DARK_DB), 0.0f, 1.0f);
	}

	void LightBoard::take(const SoundLight *latest, double elapsed)
	{
		for (auto &module : modules)
			for (auto &age : module.ages)
				if (age >= 0.0)
					age += elapsed;
		if (latest == nullptr)
			return;
		for (std::size_t m = 0; m < modules.size(); ++m)
		{
			auto &module = modules[m];
			const auto &heard = latest->modules[m];
			float whole = 0.0f;
			int lowest = MAX_RANK;
			module.fundamental = 0.0f;
			for (std::size_t p = 0; p < module.level.size(); ++p)
			{
				const auto &pitch = heard.pitches[p];
				whole += pitch.power;
				module.level[p] = levelOf(pitch.power);
				module.hz[p] = pitch.hz;
				module.mode[p] = pitch.mode;
				if (module.level[p] > 0.0f && pitch.mode < lowest)
				{
					lowest = pitch.mode;
					module.fundamental = pitch.hz;
				}
			}
			module.loudness = levelOf(whole);
			module.strings = heard.strings;
			module.strings.scale(whole > 0.0f ? 1.0f / whole : 0.0f);
			// The strokes given before the window opened are gone.
			const unsigned strokes = counting ? std::min(heard.strokes - counted[m], static_cast<unsigned>(RINGS)) : 0u;
			counted[m] = heard.strokes;
			for (unsigned i = 0; i < strokes; ++i)
			{
				std::rotate(module.ages.begin(), module.ages.end() - 1, module.ages.end());
				module.ages.front() = 0.0;
			}
		}
		counting = true;
	}

	void LightBoard::rest(const SolvedBodies &bodies)
	{
		++rested;
		for (std::size_t m = 0; m < modules.size(); ++m)
		{
			modules[m].fades = bodies.fades[m];
			auto &resting = modules[m].resting;
			resting.fill(0.0f);
			auto body = bodies.modules[m];
			const auto *topology = TopologyRegistry::forGeometry(body.geom);
			if (topology == nullptr)
				continue;
			body.airway = nullptr; // the mouth at rest
			ModeBuffer modes;
			topology->computeModes(body, topology->fundamental(body), modes);
			ModuleLight struck;
			float most = 0.0f;
			for (const auto &mode : modes)
			{
				const double sent = mode.at_e * mode.at_p;
				struck.add(mode.f, sent * sent / std::max(mode.f, 1.0), 0);
			}
			for (const auto &pitch : struck.pitches)
				most = std::max(most, pitch.power);
			if (most > 0.0f)
				for (std::size_t p = 0; p < resting.size(); ++p)
					if (struck.pitches[p].power > 0.0f)
						resting[p] = std::max(0.0f, 1.0f + 10.0f * std::log10(struck.pitches[p].power / most) / REST_RANGE_DB);
		}
	}
}
