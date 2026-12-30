// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <cmath>
#include <memory>
#include <string>
#include <utility>
#include <vector>
#include "core/engine/Engine.h"
#include "core/feel/AttackField.h"
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/LiveStrokes.h"
#include "core/feel/MirrorConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/feel/answer/TimingConstants.hpp"
#include "support/measure/AllocationTracker.h"
#include "support/stage/PhraseStage.h"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	using namespace instrument;

	// A song with Feel on a preset: its first modules play a written roll each. lines: the tracks after them, that play and follow nobody.
	struct FeelSong
	{
		PhraseStage stage;
		std::unique_ptr<AttackField> feel = std::make_unique<AttackField>();
		std::unique_ptr<LiveStrokes> live;
		// A hand on the keys of the last module, that makes no sound of its own here: quarters.
		struct Touch
		{
			double at = 0.0, length = 0.1;
			float strength = 0.7f;
			int key = 60;
		};
		std::vector<Touch> hand;
		static constexpr int HAND = NUM_MODULES - 1;

		FeelSong(const char *preset, float middle, int modules, float loose = instrument::timing::LOOSE, float mirrored = instrument::mirror::SHARE, int lines = 0, float answering = instrument::exchange::SHARE)
			: stage(preset, false, [=](Settings &settings)
					{
						for (int m = 0; m < NUM_MODULES; ++m)
						{
							const std::string prefix(ParameterRegistry::modulePrefix(m));
							settings.values.at(prefix + SEQ_ROUTE_ID) = m < modules + lines ? 1.0f : 0.0f;
							settings.values.at(prefix + "feel") = m < modules ? 1.0f : 0.0f;
							settings.values.at(prefix + "feel_middle") = middle;
							settings.values.at(prefix + "feel_max") = std::max(middle, 0.9f);
							settings.values.at(prefix + instrument::timing::LOOSE_ID) = loose;
							settings.values.at(prefix + instrument::mirror::ID) = mirrored;
							settings.values.at(prefix + instrument::exchange::ID) = answering;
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
		std::vector<float> play(double quarters, int block, bool counting = false, double from = 0.0)
		{
			const int total = static_cast<int>(std::lround(quarters * PhraseStage::QUARTER_SAMPLES));
			std::vector<float> left(static_cast<std::size_t>(total)), right(left);
			TransportState transport;
			transport.playing = true;
			transport.bpm = PhraseStage::BPM;
			if (counting)
				AllocationTracker::begin();
			const auto sample = [from](double at) { return static_cast<int>(std::lround((at - from) * PhraseStage::QUARTER_SAMPLES)); };
			for (int at = 0; at < total; at += block)
			{
				transport.ppq = from + at / PhraseStage::QUARTER_SAMPLES;
				OutputBuses buses;
				buses.mainLeft = left.data() + at;
				buses.mainRight = right.data() + at;
				stage.engine->beginBlock(transport);
				const int count = std::min(block, total - at);
				for (int start = 0; start < count;)
				{
					int until = count;
					for (const auto &one : hand)
						for (const bool down : {false, true})
							if (const int here = sample(down ? one.at : one.at + one.length) - at; here == start)
								feel->touch(one.key, down ? one.strength : 0.0f, 1u << HAND, true);
							else if (here > start)
								until = std::min(until, here);
					live->render(*stage.engine, buses, transport, DEFAULT_SAMPLE_RATE, start, until - start);
					start = until;
				}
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
