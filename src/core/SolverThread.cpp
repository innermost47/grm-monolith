// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SolverThread.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <vector>
#include "core/NetworkSolver.h"
#include "core/NoteFades.h"
#include "core/ParameterRegistry.h"
#include "models/Settings.hpp"

namespace instrument
{
	namespace
	{
		constexpr float PARAMETER_CHANGE_EPSILON = 1e-5f;
		constexpr auto POLL_INTERVAL = std::chrono::milliseconds(5);
		constexpr int SETTLE_POLLS = 10; // at most, while a preset is being written
	}

	SolverThread::SolverThread(const ParameterSource &src, TripleBuffer<Model> &out, const SequencerData *sequencerData,
							   TripleBuffer<PatternModel> *patternOutput, TripleBuffer<SolvedBodies> *window)
		: source(src), output(out), sequencer(sequencerData), shown(window)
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
		const auto fades = std::make_unique<NoteFades>();

		while (!shouldStop.load())
		{
			std::uint32_t generation = 0;
			bool selectorMoved = false;
			const auto read = [&]
			{
				// Read before the parameters (PatternSoundSync writes them, then raises it).
				generation = sequencer != nullptr ? sequencer->soundGeneration.load() : 0;
				bool changed = false;
				for (std::size_t i = 0; i < defs.size(); ++i)
				{
					const float val = source.valueAt(i);
					if (std::abs(val - lastValues[i]) > PARAMETER_CHANGE_EPSILON)
					{
						lastValues[i] = val;
						settings.values[defs[i].id] = val;
						selectorMoved |= defs[i].type == ParamType::Choice;
						changed = true;
					}
				}
				dirty |= changed;
				return changed;
			};
			// A preset is written one parameter at a time. Wait for its last one: the engine then sees one
			// instrument replace another, never a mixture of the two.
			if (read() && selectorMoved)
				for (int poll = 0; poll < SETTLE_POLLS && !shouldStop.load(); ++poll)
				{
					std::this_thread::sleep_for(POLL_INTERVAL);
					if (!read())
						break;
				}

			const double rate = sampleRate.load();
			if (rate > 0.0 && (dirty || rate != solvedRate))
			{
				auto &slot = output.writeSlot();
				if (NetworkSolver::solve(settings, rate, slot, &roomCache))
				{
					slot.generation = generation;
					output.publish(); // the sound first; nobody writes in this slot before the next solve
					if (shown != nullptr)
					{
						fades->solve(slot, rate, shown->writeSlot());
						shown->publish();
					}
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
