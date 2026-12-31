// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/engine/SolverThread.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <iterator>
#include <vector>
#include "core/mix/MixerConstants.hpp"
#include "core/bodies/NetworkSolver.h"
#include "core/rolls/NoteFades.h"
#include "core/modules/ParameterRegistry.h"
#include "core/sequencer/PatternInstruments.h"
#include "models/modules/Settings.hpp"

namespace instrument
{
	namespace
	{
		constexpr float PARAMETER_CHANGE_EPSILON = 1e-5f;
		constexpr auto POLL_INTERVAL = std::chrono::milliseconds(5);
		constexpr int SETTLE_POLLS = 10; // at most, while a preset is being written
	}

	SolverThread::SolverThread(const ParameterSource &src, TripleBuffer<Model> &out, const SequencerData *sequencerData,
							   TripleBuffer<SceneModel> *sceneOutput, TripleBuffer<SolvedBodies> *window, TripleBuffer<MixLevels> *levels)
		: source(src), output(out), sequencer(sequencerData), shown(window), faders(levels)
	{
		if (sequencer != nullptr && sceneOutput != nullptr)
			sceneSounds = std::make_unique<SceneSoundSolver>(*sequencer, *sceneOutput);
		worker = std::thread(&SolverThread::run, this);
	}

	SolverThread::~SolverThread()
	{
		shouldStop.store(true);
		if (worker.joinable())
			worker.join();
	}

	void SolverThread::hear(Reading &reading) const
	{
		reading.heard = reading.held;
		reading.version = 0;
		if (sequencer == nullptr || reading.scene < 0)
			return;
		const auto version = sequencer->sounds.version(reading.scene); // before its sound, which may change meanwhile: it is read again then
		reading.heard = sequencer->lineupIn(reading.scene);
		if (!reading.isHeard())
			reading.version = version;
	}

	void SolverThread::compose(const Settings &settings, const Reading &reading, Settings &heard) const
	{
		heard = settings;
		for (int m = 0; m < NUM_MODULES; ++m)
			if (reading.heard.number(m) != reading.held.number(m))
				if (const auto part = sequencer->sounds.instrument(reading.scene, m, reading.heard.number(m)))
					PatternInstruments::put(heard, m, *part);
	}

	void SolverThread::sendFaders(const Settings &settings, const Reading &reading, std::uint32_t rank)
	{
		auto &levels = faders->writeSlot();
		for (int p = 0; p < place::COUNT; ++p)
			levels.places[p] = mixer::levelOf(settings, ParameterRegistry::modulePrefix(p));
		levels.master = settings[mixer::MASTER_ID];
		levels.generation = reading.generation;
		levels.scene = reading.scene;
		levels.lineup = reading.heard;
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
		bool dirty = true, faderMoved = false;
		Reading solved;
		RoomDesignCache roomCache;
		Settings heard;
		const auto inSight = std::make_unique<Model>(); // too large for the stack
		const auto fades = std::make_unique<NoteFades>();

		while (!shouldStop.load())
		{
			Reading reading;
			bool selectorMoved = false, whole = true;
			const auto read = [&]
			{
				// Read before the parameters (SceneSoundSync writes them, then raises it).
				const std::uint32_t writes = sequencer != nullptr ? sequencer->knobs.writes.load() : 0;
				if (sequencer != nullptr)
				{
					reading.generation = sequencer->soundGeneration.load();
					reading.scene = sequencer->knobs.scene.load();
					reading.held = Lineup::at(sequencer->knobs.lineup.load());
				}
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
				whole = sequencer == nullptr || (writes % 2 == 0 && sequencer->knobs.writes.load() == writes);
				return changed;
			};
			// A preset is written one parameter at a time. Wait for its last one: the engine then sees one
			// instrument replace another, never a mixture of the two.
			if ((read() && selectorMoved) || !whole)
				for (int poll = 0; poll < SETTLE_POLLS && !shouldStop.load(); ++poll)
				{
					std::this_thread::sleep_for(POLL_INTERVAL);
					if (!read() && whole)
						break;
				}
			if (!whole)
				continue; // still being written: what was read of it is kept for the next turn

			hear(reading);
			dirty |= reading.heard != solved.heard || reading.version != solved.version;
			const double rate = sampleRate.load();
			if (rate > 0.0 && (dirty || faderMoved || rate != solvedRate))
			{
				if (!reading.isHeard())
					compose(settings, reading, heard);
				const auto &sounding = reading.isHeard() ? settings : heard;
				if (dirty || rate != solvedRate)
				{
					auto &slot = output.writeSlot();
					if (NetworkSolver::solve(sounding, rate, slot, &roomCache))
					{
						slot.generation = reading.generation;
						slot.rank = ++rank;
						slot.scene = reading.scene;
						slot.lineup = reading.heard;
						output.publish(); // the sound first; nobody writes in this slot before the next solve
						if (shown != nullptr && (reading.isHeard() || NetworkSolver::solve(settings, rate, *inSight, &roomCache)))
						{
							fades->solve(reading.isHeard() ? slot : *inSight, rate, shown->writeSlot());
							shown->writeSlot().rank = rank;
							shown->publish();
						}
					}
					solvedRate = rate;
					solved = reading;
					dirty = false;
				}
				else
					sendFaders(sounding, reading, ++rank);
				faderMoved = false;
			}
			if (sceneSounds != nullptr)
				sceneSounds->update(rate, &roomCache);
			finished.fetch_add(1);

			std::this_thread::sleep_for(POLL_INTERVAL);
		}
	}
}
