// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/room/RoomAcoustics.h"
#include "models/room/RoomConfig.hpp"

namespace instrument
{
	// The feedback delay network that stands for a room: one line per free path, each losing per band what its length
	// takes of the room's reverberation time, at the reverberant level of Hopkins-Stryker. Runs on the solver thread.
	class RoomNetworkDesign
	{
	public:
		static void design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room);
	};
}
