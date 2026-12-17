// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/PatternSnapshot.hpp"

namespace instrument
{
	// One grid gesture or pattern operation. Transport and the playhead never belong to an edit.
	struct SequenceEdit
	{
		int target = 0, selected = 0;
		PatternSnapshot pattern;
		std::array<bool, SEQ_TRACKS> mute{}, solo{};
		float tempo = 0;
		bool live = false;
	};
}
