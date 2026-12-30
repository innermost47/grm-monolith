// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "models/sequencer/PatternId.hpp"
#include "models/sequencer/TrackPattern.hpp"

namespace instrument
{
	// The patterns of every track in every scene. A place is made for one the first time it is written: until then, reading it
	// gives a blank one. Nothing is freed before the store itself, so the audio thread reads without lock nor allocation.
	class PatternStore
	{
	public:
		PatternStore();
		~PatternStore();

		const TrackPattern &read(PatternId id) const; // any thread
		TrackPattern &write(PatternId id);			  // never on the audio thread
		bool isUntouched(PatternId id) const;
		void reset(PatternId id);

	private:
		TrackPattern *found(PatternId id) const { return id.valid() ? places[static_cast<std::size_t>(id.index())].load(std::memory_order_acquire) : nullptr; }
		std::array<std::atomic<TrackPattern *>, PatternId::COUNT> places{};
		std::array<TrackPattern, SEQ_TRACKS> blank;
		PatternStore(const PatternStore &) = delete;
		PatternStore &operator=(const PatternStore &) = delete;
	};
}
