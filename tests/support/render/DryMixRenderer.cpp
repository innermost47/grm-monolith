// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/render/DryMixRenderer.h"
#include <cmath>
#include <memory>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/mix/OutputBuses.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	namespace
	{
		constexpr float QUIETEST_MASTER_DB = -30.0f; // the bottom of coup_level: stems far below any nonlinearity
	}

	DryMixRenderer::Result DryMixRenderer::render(const std::vector<std::pair<std::string, float>> &overrides,
												   const std::vector<int> &notes, float velocity, double seconds)
	{
		Result result;
		auto settings = instrument::ParameterRegistry::defaults();
		for (const auto &[id, value] : overrides)
			settings.values[id] = value;
		settings.values["coup_level"] = QUIETEST_MASTER_DB;

		auto engine = std::make_unique<instrument::Engine>();
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		if (!instrument::NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, result.model) || !engine->updateModel(result.model))
			return result;
		for (int note : notes)
			engine->noteOn(note, velocity);

		const double masterGain = std::pow(10.0, (result.model.masterLevel + instrument::MASTER_HEADROOM_DB) / instrument::DB_PER_AMPLITUDE_DECADE) *
								  result.model.masterAutoGain;
		std::vector<float> mainL(RENDER_BLOCK_SIZE), mainR(RENDER_BLOCK_SIZE);
		std::vector<float> stems[2 * instrument::NUM_MODULES];
		instrument::OutputBuses buses;
		buses.mainLeft = mainL.data();
		buses.mainRight = mainR.data();
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
		{
			stems[2 * m].assign(RENDER_BLOCK_SIZE, 0.0f);
			stems[2 * m + 1].assign(RENDER_BLOCK_SIZE, 0.0f);
			buses.placeLeft[m] = stems[2 * m].data();
			buses.placeRight[m] = stems[2 * m + 1].data();
		}

		const int blocks = static_cast<int>(seconds * DEFAULT_SAMPLE_RATE / RENDER_BLOCK_SIZE);
		for (int b = 0; b < blocks; ++b)
		{
			engine->beginBlock();
			engine->renderRange(buses, 0, RENDER_BLOCK_SIZE);
			engine->endBlock();
			for (size_t i = 0; i < RENDER_BLOCK_SIZE; ++i)
			{
				double l = 0.0, r = 0.0;
				for (int m = 0; m < instrument::NUM_MODULES; ++m)
				{
					l += stems[2 * m][i];
					r += stems[2 * m + 1][i];
				}
				result.left.push_back(l / masterGain);
				result.right.push_back(r / masterGain);
			}
		}
		result.ok = true;
		return result;
	}
}
