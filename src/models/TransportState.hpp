// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once

namespace instrument
{
	// Musical position of the first sample of an audio block.
	struct TransportState
	{
		bool playing = false;
		double ppq = 0.0; // position in quarter notes
		double bpm = 120.0;
	};
}
