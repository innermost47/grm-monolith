// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>

namespace instrument
{
	// What a sequencer track keeps across patterns (it plays its module, with that module's exciter).
	struct TrackState
	{
		std::atomic<bool> mute{false};
		std::atomic<bool> solo{false}; // while any track is soloed, only soloed tracks play
	};
}
