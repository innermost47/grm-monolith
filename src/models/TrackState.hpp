// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include "models/DrawRules.hpp"

namespace instrument
{
	// What a sequencer track keeps across scenes (it plays its module, with that module's exciter).
	struct TrackState
	{
		// The UI changes requested. Only the audio thread commits it on a bar boundary.
		std::atomic<bool> requested{true}, running{true};
		std::atomic<bool> alone{false}; // a tanpura that plays by itself, while the transport is at rest. Never saved.
		std::atomic<bool> mute{false};
		std::atomic<bool> solo{false}; // while any track is soloed, only soloed tracks play
		std::atomic<bool> armed{false}; // a take writes in the armed tracks or, when none is, in the chosen one
		DrawRules draw;
	};
}
