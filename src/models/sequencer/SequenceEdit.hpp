// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/scenes/SceneSnapshot.hpp"

namespace instrument
{
	// One grid gesture or scene operation. Transport and the playhead never belong to an edit.
	struct SequenceEdit
	{
		int target = 0, selected = 0;
		SceneSnapshot scene;
		std::array<bool, SEQ_TRACKS> mute{}, solo{};
		bool live = false;
		PatternId brought{-1, -1, -1};	 // a pattern that came with its instrument
		std::optional<SceneSound> sound; // then, that of the knobs
	};
}
