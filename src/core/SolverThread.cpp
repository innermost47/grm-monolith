// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SolverThread.h"
#include <chrono>
#include <cmath>
#include <vector>
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "models/Settings.hpp"

namespace instrument
{
	namespace
	{
		constexpr float PARAMETER_CHANGE_EPSILON = 1e-5f;
		constexpr float UNSET_PARAMETER_VALUE = -9999.0f;
		constexpr auto POLL_INTERVAL = std::chrono::milliseconds(5);
	}

	SolverThread::SolverThread(juce::AudioProcessorValueTreeState &apvts, Mailbox<Model> &box)
		: tree(apvts), mailbox(box)
	{
		worker = std::thread(&SolverThread::run, this);
	}

	SolverThread::~SolverThread()
	{
		shouldStop.store(true);
		if (worker.joinable())
			worker.join();
	}

	void SolverThread::run()
	{
		const auto &defs = ParameterRegistry::definitions();
		std::vector<float> lastValues(defs.size(), UNSET_PARAMETER_VALUE);
		bool hasModel = false;

		while (!shouldStop.load())
		{
			mailbox.collect();

			bool changed = false;
			Settings settings;

			for (size_t i = 0; i < defs.size(); ++i)
			{
				float val = *tree.getRawParameterValue(defs[i].id);
				if (std::abs(val - lastValues[i]) > PARAMETER_CHANGE_EPSILON)
				{
					changed = true;
					lastValues[i] = val;
				}
				settings.values[defs[i].id] = val;
			}

			if (changed || !hasModel)
			{
				auto *newModel = new Model();
				NetworkSolver::solve(settings, sampleRate.load(), *newModel);
				hasModel = true;
				mailbox.post(newModel);
			}

			std::this_thread::sleep_for(POLL_INTERVAL);
		}
	}
}
