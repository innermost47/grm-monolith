// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// One pattern of one track, in one scene. Without a scene, it is none at all.
	struct PatternId
	{
		int scene = -1, track = 0, pattern = 0;

		static constexpr int COUNT = SEQ_SCENES * SEQ_TRACKS * SEQ_PATTERNS;
		static constexpr PatternId at(int index)
		{
			return index < 0 ? PatternId{} : PatternId{index / (SEQ_TRACKS * SEQ_PATTERNS), index / SEQ_PATTERNS % SEQ_TRACKS, index % SEQ_PATTERNS};
		}
		constexpr bool valid() const
		{
			return scene >= 0 && scene < SEQ_SCENES && track >= 0 && track < SEQ_TRACKS && pattern >= 0 && pattern < SEQ_PATTERNS;
		}
		constexpr int index() const { return valid() ? (scene * SEQ_TRACKS + track) * SEQ_PATTERNS + pattern : -1; }
		constexpr bool operator==(const PatternId &other) const { return index() == other.index(); }
		constexpr bool operator!=(const PatternId &other) const { return !(*this == other); }
		constexpr bool operator<(const PatternId &other) const { return index() < other.index(); }
	};
}
