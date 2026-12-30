// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/engine/Engine.h"
#include "core/rolls/PhrasePlayer.h"
#include "models/modules/Settings.hpp"
#include "support/reference/TestConstants.hpp"

namespace grmtest
{
	// The engine, one sequencer and its phrase player, run block by block like the plugin, at 120 bpm.
	class PhraseStage
	{
	public:
		static constexpr double BPM = 120.0;
		static constexpr double QUARTER_SAMPLES = DEFAULT_SAMPLE_RATE * instrument::SECONDS_PER_MINUTE / BPM;
		using Change = std::function<void(instrument::Settings &)>;

		// The preset on the module(s) it uses, the first one played by its track; `alone`: every other module is off.
		explicit PhraseStage(const char *preset, bool alone = false, const Change &change = {});

		// Left channel from musical position `from`, for `quarters`.
		std::vector<float> play(double from, double quarters, int block, bool countAllocations = false);
		// The same notes under a hand, from the start: each key goes down and up on the sample where the player puts it.
		std::vector<float> playByHand(const instrument::Phrase::Notes &notes, double quarters, int block);

		std::unique_ptr<instrument::SequencerData> data = std::make_unique<instrument::SequencerData>();
		std::unique_ptr<instrument::Model> model = std::make_unique<instrument::Model>(); // that the engine plays
		std::unique_ptr<instrument::Engine> engine = std::make_unique<instrument::Engine>();
		instrument::PatternCue cue{*data};
		instrument::PhrasePlayer player{*data, cue};
		std::size_t allocations = 0;
		std::vector<float> stem; // what the first module alone sent, of the last play()
	};
}
