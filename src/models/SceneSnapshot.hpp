// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "models/SceneTiming.hpp"
#include <optional>
#include "core/CoreConstants.hpp"
#include "models/SceneSound.hpp"
#include "models/Phrase.hpp"
#include "models/StepValues.hpp"
#include <memory>

namespace instrument
{
	// A scene copied out of the shared state, its steps and its sound: what the clipboard holds.
	struct SceneSnapshot
	{
		SceneTiming timing{};
		std::array<int, SEQ_TRACKS> bars{};
		std::array<std::array<StepValues, SEQ_CAPACITY>, SEQ_TRACKS> tracks;
		std::array<std::array<int, SEQ_CURVES>, SEQ_TRACKS> curveTargets{};
		std::array<std::shared_ptr<const Phrase>, SEQ_TRACKS> phrases;
		// Whether both play the same steps, curves and phrases.
		bool sameMusic(const SceneSnapshot &other) const
		{
			return bars == other.bars && tracks == other.tracks && curveTargets == other.curveTargets && samePhrases(other);
		}
		bool samePhrases(const SceneSnapshot &other) const
		{
			for (std::size_t t = 0; t < phrases.size(); ++t)
				if (phrases[t] != other.phrases[t] && !(phrases[t] && other.phrases[t] && *phrases[t] == *other.phrases[t]))
					return false;
			return true;
		}
		std::optional<SceneSound> sound;
	};
}
