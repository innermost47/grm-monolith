// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "support/stage/PhraseStage.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/NetworkSolver.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ModuleGeom.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/render/PresetSound.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	PhraseStage::PhraseStage(const char *preset, bool alone, const Change &change)
	{
		auto settings = ParameterRegistry::defaults();
		for (const auto &[id, value] : PresetSound::load(preset))
			settings.values[id] = value;
		for (int m = 1; alone && m < NUM_MODULES; ++m)
			settings.values.at(std::string(ParameterRegistry::modulePrefix(m)) + "geom") = GEOM_OFF;
		settings.values.at(std::string(ParameterRegistry::modulePrefix(0)) + SEQ_ROUTE_ID) = 1.0f;
		if (change)
			change(settings);
		NetworkSolver::solve(settings, DEFAULT_SAMPLE_RATE, *model);
		engine->prepare(DEFAULT_SAMPLE_RATE, RENDER_BLOCK_SIZE);
		engine->updateModel(*model);
		engine->setGestures(&player);
		cue.enter(0);
	}

	std::vector<float> PhraseStage::play(double from, double quarters, int block, bool countAllocations)
	{
		const int total = static_cast<int>(std::lround(quarters * QUARTER_SAMPLES));
		std::vector<float> left(static_cast<size_t>(total)), right(static_cast<size_t>(total));
		stem.assign(static_cast<size_t>(total), 0.0f);
		TransportState transport;
		transport.playing = true;
		transport.bpm = BPM;
		if (countAllocations)
			AllocationTracker::begin();
		for (int at = 0; at < total; at += block)
		{
			transport.ppq = from + at / QUARTER_SAMPLES;
			OutputBuses buses;
			buses.mainLeft = left.data() + at;
			buses.mainRight = right.data() + at;
			buses.placeLeft[0] = stem.data() + at;
			engine->beginBlock(transport);
			player.render(*engine, buses, transport, DEFAULT_SAMPLE_RATE, 0, std::min(block, total - at));
			engine->endBlock();
		}
		if (countAllocations)
			allocations = AllocationTracker::end();
		return left;
	}

	std::vector<float> PhraseStage::playByHand(const Phrase::Notes &notes, double quarters, int block)
	{
		struct Move
		{
			int sample, note;
			float velocity; // 0: the key comes up
		};
		std::vector<Move> moves;
		// The player looks half a sample ahead.
		const auto sampleOf = [](double time) { return std::max(0, static_cast<int>(std::ceil(time * QUARTER_SAMPLES - 0.5))); };
		for (const auto &n : notes)
		{
			moves.push_back({sampleOf(n.start), n.note, n.velocity});
			moves.push_back({sampleOf(n.end()), n.note, 0.0f});
		}
		std::stable_sort(moves.begin(), moves.end(), [](const Move &a, const Move &b)
						 { return a.sample != b.sample ? a.sample < b.sample : a.velocity == 0.0f && b.velocity > 0.0f; });
		const int total = static_cast<int>(std::lround(quarters * QUARTER_SAMPLES));
		std::vector<float> left(static_cast<size_t>(total)), right(static_cast<size_t>(total));
		TransportState transport;
		transport.playing = true;
		transport.bpm = BPM;
		auto next = moves.begin();
		for (int at = 0; at < total; at += block)
		{
			transport.ppq = at / QUARTER_SAMPLES;
			OutputBuses buses;
			buses.mainLeft = left.data() + at;
			buses.mainRight = right.data() + at;
			engine->beginBlock(transport);
			const int size = std::min(block, total - at);
			for (int done = 0; done < size;)
			{
				for (; next != moves.end() && next->sample <= at + done; ++next)
					next->velocity > 0.0f ? engine->noteOn(next->note, next->velocity) : engine->noteOff(next->note);
				const int until = next != moves.end() ? std::min(size, next->sample - at) : size;
				engine->renderRange(buses, done, until - done);
				done = until;
			}
			engine->endBlock();
		}
		return left;
	}
}
