// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/feel/answer/LiveSolo.h"
#include <algorithm>
#include "core/feel/answer/ExchangeConstants.hpp"
#include "core/feel/answer/GrooveConstants.hpp"

namespace instrument
{
	void LiveSolo::plan(const Exchange &asked, const StrokeParts &parts, double secondsPerQuarter, LivePlan &found)
	{
		found.count = 0;
		float loudest = 1.0e-3f;
		for (int i = 0; i < asked.count; ++i)
			loudest = std::max(loudest, asked.strokes[static_cast<std::size_t>(i)].force);
		const double apart = 0.5 * groove::HAND_SECONDS / secondsPerQuarter, level = exchange::SOFT + exchange::FIRM * std::min(1.0f, loudest);
		bool other = false;
		for (int i = 0; i < asked.count; ++i)
		{
			const auto &one = asked.strokes[static_cast<std::size_t>(i)];
			if (found.count > 0 && one.quarter - found[found.count - 1].at < apart)
				continue; // faster than his two hands
			const float strong = one.force / loudest;
			const int key = parts.of(strong, one.onBeat, other);
			found.add({one.quarter, one.quarter + exchange::RINGS, key / MIDI_KEY_COUNT, key % MIDI_KEY_COUNT, static_cast<float>(std::min(1.0, level * std::max<double>(exchange::FAINTEST, strong)))});
		}
		for (int i = 0; i + 1 < found.count; ++i)
			found[i].until = std::min(found[i].until, found[i + 1].at - exchange::APART);
	}
}
