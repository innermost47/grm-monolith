// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/SolverThread.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <vector>
#include "core/MixerConstants.hpp"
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
							   TripleBuffer<PatternModel> *patternOutput, TripleBuffer<SolvedBodies> *window, TripleBuffer<MixLevels> *levels)
		: source(src), output(out), sequencer(sequencerData), shown(window), faders(levels)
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

	void SolverThread::sendFaders(const Settings &settings, std::uint32_t generation, std::uint32_t rank)
	{
		auto &levels = faders->writeSlot();
		for (int m = 0; m < NUM_MODULES; ++m)
			levels.modules[m] = mixer::levelOf(settings, ParameterRegistry::modulePrefix(m));
		levels.master = settings[mixer::MASTER_ID];
		levels.generation = generation;
		levels.rank = rank;
		faders->publish();
	}

	void SolverThread::run()
	{
		const auto &defs = ParameterRegistry::definitions();
		Settings settings = ParameterRegistry::snapshot(source);
		std::vector<float> lastValues(defs.size());
		for (std::size_t i = 0; i < defs.size(); ++i)
			lastValues[i] = settings.values[defs[i].id];
		std::vector<bool> isFader(defs.size());
		for (std::size_t i = 0; i < defs.size(); ++i)
			isFader[i] = faders != nullptr && mixer::isLevel(defs[i].id);
		std::uint32_t rank = 0;

		double solvedRate = 0.0;
		bool dirty = true;
		RoomDesignCache roomCache;
		const auto fades = std::make_unique<NoteFades>();

		while (!shouldStop.load())
		{
			std::uint32_t generation = 0;
			bool selectorMoved = false, faderMoved = false;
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
						(isFader[i] ? faderMoved : changed) = true;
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
					slot.rank = ++rank;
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
			else if (faderMoved)
				sendFaders(settings, generation, ++rank);
			if (patternSounds != nullptr)
				patternSounds->update(rate, &roomCache);
			finished.fetch_add(1);

			std::this_thread::sleep_for(POLL_INTERVAL);
		}
	}
}
