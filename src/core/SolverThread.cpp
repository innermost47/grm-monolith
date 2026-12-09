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

	SolverThread::SolverThread(const ParameterSource &src, TripleBuffer<Model> &out, const SequencerData *sequencerData,
							   TripleBuffer<PatternModel> *patternOutput)
		: source(src), output(out), sequencer(sequencerData)
	{
		if (sequencer != nullptr && patternOutput != nullptr)
			patternSounds = std::make_unique<PatternSoundSolver>(*sequencer, *patternOutput);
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
			// Read before the parameters (PatternSoundSync writes them, then raises it).
			const std::uint32_t generation = sequencer != nullptr ? sequencer->soundGeneration.load() : 0;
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
				auto &slot = output.writeSlot();
				if (NetworkSolver::solve(settings, rate, slot, &roomCache))
				{
					slot.generation = generation;
					output.publish();
				}
				solvedRate = rate;
				dirty = false;
			}
			if (patternSounds != nullptr)
				patternSounds->update(rate, &roomCache);

			std::this_thread::sleep_for(POLL_INTERVAL);
		}
	}
}
