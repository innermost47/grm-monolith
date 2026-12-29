// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cstdint>

namespace instrument
{
	// A single impulse can be in flight while an earlier note is ringing.
	struct FeelReply
	{
		int key = -1, next = -1;
		int remaining = 0, length = 0;
		float strength = 0.0f;
		double last = -1.0, effort = 0.0;
		int previous = -1;
		std::uint64_t crest = 0;
	};
}
