// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A single impulse can be in flight while an earlier note is ringing.
	struct FeelReply
	{
		int key = -1, next = -1;
		int wait = 0, remaining = 0, length = 0;
		float strength = 0.0f;
	};
}
