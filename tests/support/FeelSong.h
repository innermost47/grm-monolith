// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "core/AttackField.h"
#include "core/LiveStrokes.h"
#include "core/ParameterRegistry.h"
#include "core/TimingConstants.hpp"
#include "support/AllocationTracker.h"
#include "support/PhraseStage.h"
#include "support/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	// A song with Feel on a preset: its first modules play a written roll each.
	struct FeelSong
	{
		PhraseStage stage;
		std::unique_ptr<AttackField> feel = std::make_unique<AttackField>();
		std::unique_ptr<LiveStrokes> live;

		FeelSong(const char *preset, float middle, int modules, float loose = instrument::timing::LOOSE)
			: stage(preset, false, [=](Settings &settings)
					{
						for (int m = 0; m < NUM_MODULES; ++m)
						{
							const std::string prefix(ParameterRegistry::modulePrefix(m));
							settings.values.at(prefix + SEQ_ROUTE_ID) = m < modules ? 1.0f : 0.0f;
							settings.values.at(prefix + "feel") = m < modules ? 1.0f : 0.0f;
							settings.values.at(prefix + "feel_middle") = middle;
							settings.values.at(prefix + "feel_max") = std::max(middle, 0.9f);
							settings.values.at(prefix + instrument::timing::LOOSE_ID) = loose;
						}
					})
		{
			live = std::make_unique<LiveStrokes>(*stage.data, stage.cue, stage.player);
			stage.engine->listen(*feel, stage.data.get());
		}
		void write(int track, std::vector<PhraseNote> notes)
		{
			Phrase phrase;
			phrase.enabled = true;
			phrase.length = phrase.loopEnd = 8.0;
			phrase.notes = std::move(notes);
			stage.data->phrases.set({0, track, 0}, phrase);
		}
		std::vector<float> play(double quarters, int block, bool counting = false)
		{
			const int total = static_cast<int>(std::lround(quarters * PhraseStage::QUARTER_SAMPLES));
			std::vector<float> left(static_cast<std::size_t>(total)), right(left);
			TransportState transport;
			transport.playing = true;
			transport.bpm = PhraseStage::BPM;
			if (counting)
				AllocationTracker::begin();
			for (int at = 0; at < total; at += block)
			{
				transport.ppq = at / PhraseStage::QUARTER_SAMPLES;
				OutputBuses buses;
				buses.mainLeft = left.data() + at;
				buses.mainRight = right.data() + at;
				stage.engine->beginBlock(transport);
				live->render(*stage.engine, buses, transport, DEFAULT_SAMPLE_RATE, 0, std::min(block, total - at));
				stage.engine->endBlock();
			}
			if (counting)
				stage.allocations = AllocationTracker::end();
			return left;
		}
	};

	inline PhraseNote note(double start, double length, int key, float velocity)
	{
		PhraseNote one;
		one.start = start;
		one.length = length;
		one.note = key;
		one.velocity = velocity;
		return one;
	}
	inline std::vector<PhraseNote> beats(int key, double from)
	{
		std::vector<PhraseNote> all;
		for (double at = from; at < 8.0; at += 2.0)
			all.push_back(note(at, 0.25, key, 0.6f));
		return all;
	}
}
