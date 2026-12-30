// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// A sequencer step boundary falling inside the current audio block.
	struct StepEvent
	{
		int sampleOffset = 0;
		int step = 0;
		double ppq = 0.0;
	};
}
