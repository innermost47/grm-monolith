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
		constexpr auto POLL_INTERVAL = std::chrono::milliseconds(5);
	}

	SolverThread::SolverThread(const ParameterSource &src, TripleBuffer<Model> &out)
		: source(src), output(out)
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
		Settings settings = ParameterRegistry::snapshot(source);
		std::vector<float> lastValues(defs.size());
		for (std::size_t i = 0; i < defs.size(); ++i)
			lastValues[i] = settings.values[defs[i].id];

		double solvedRate = 0.0;
		bool dirty = true;
		RoomDesignCache roomCache;

		while (!shouldStop.load())
		{
			for (std::size_t i = 0; i < defs.size(); ++i)
			{
				const float val = source.valueAt(i);
				if (std::abs(val - lastValues[i]) > PARAMETER_CHANGE_EPSILON)
				{
					lastValues[i] = val;
					settings.values[defs[i].id] = val;
					dirty = true;
				}
			}

			const double rate = sampleRate.load();
			if (rate > 0.0 && (dirty || rate != solvedRate))
			{
				if (NetworkSolver::solve(settings, rate, output.writeSlot(), &roomCache))
					output.publish();
				solvedRate = rate;
				dirty = false;
			}

			std::this_thread::sleep_for(POLL_INTERVAL);
		}
	}
}
