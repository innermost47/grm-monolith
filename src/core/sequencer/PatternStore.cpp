// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/sequencer/PatternStore.h"
#include <algorithm>
#include <memory>

namespace instrument
{
	PatternStore::PatternStore()
	{
		for (int t = 0; t < SEQ_TRACKS; ++t)
			blank[static_cast<std::size_t>(t)].reset(t);
	}

	PatternStore::~PatternStore()
	{
		for (auto &place : places)
			delete place.load();
	}

	const TrackPattern &PatternStore::read(PatternId id) const
	{
		const auto *pattern = found(id);
		return pattern != nullptr ? *pattern : blank[static_cast<std::size_t>(std::clamp(id.track, 0, SEQ_TRACKS - 1))];
	}

	TrackPattern &PatternStore::write(PatternId id)
	{
		if (auto *pattern = found(id))
			return *pattern;
		auto fresh = std::make_unique<TrackPattern>();
		fresh->reset(id.track);
		// The interface and the session of the host may both come first.
		TrackPattern *other = nullptr;
		return places[static_cast<std::size_t>(id.index())].compare_exchange_strong(other, fresh.get(), std::memory_order_acq_rel) ? *fresh.release() : *other;
	}

	bool PatternStore::isUntouched(PatternId id) const
	{
		const auto *pattern = found(id);
		return pattern == nullptr || pattern->isUntouched(id.track);
	}

	void PatternStore::reset(PatternId id)
	{
		if (auto *pattern = found(id))
			pattern->reset(id.track);
	}
}
