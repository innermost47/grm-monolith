// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <optional>
#include "core/engine/CoreConstants.hpp"
#include "models/sequencer/PatternSnapshot.hpp"
#include "models/scenes/SceneSound.hpp"
#include "models/scenes/SceneTiming.hpp"

namespace instrument
{
	// A scene copied out of the shared state, its patterns and its sound: what the clipboard holds.
	struct SceneSnapshot
	{
		SceneTiming timing{};
		std::array<int, SEQ_TRACKS> chosen{};
		std::array<std::array<PatternSnapshot::Shared, SEQ_PATTERNS>, SEQ_TRACKS> patterns;
		std::optional<SceneSound> sound;

		const PatternSnapshot::Shared &pattern(int track, int which) const { return patterns[static_cast<std::size_t>(track)][static_cast<std::size_t>(which)]; }
		// Whether both hold the same steps, curves and phrases.
		bool sameMusic(const SceneSnapshot &other) const
		{
			for (int t = 0; t < SEQ_TRACKS; ++t)
				for (int p = 0; p < SEQ_PATTERNS; ++p)
					if (!PatternSnapshot::same(pattern(t, p), other.pattern(t, p)))
						return false;
			return true;
		}
	};
}
