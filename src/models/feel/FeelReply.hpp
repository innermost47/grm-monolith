// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A supporting voice can span several gestures without another attack.
	struct FeelReply
	{
		int key = -1;
		int remaining = 0;
		bool sustain = false;
		double last = -1.0, effort = 0.0;
		int previous = -1;
	};
}
