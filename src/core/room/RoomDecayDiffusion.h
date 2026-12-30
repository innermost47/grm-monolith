// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/room/RoomAcoustics.h"
#include "models/room/RoomConfig.hpp"

namespace instrument
{
	// The inner delay of each line's decay all-pass: together with the lines, the network's order reaches
	// ROOM_MODAL_DENSITY_SECONDS times the room's longest reverberation time (Schroeder & Logan), and never less than
	// ROOM_DECAY_DIFFUSER_MIN_RATIO of each line. Runs on the solver thread.
	class RoomDecayDiffusion
	{
	public:
		// The order the network needs (samples): 0.15 T60 fs at the frequency that reverberates longest.
		static double requiredOrder(const RoomAcoustics &acoustics, double sampleRate);
		// Reads room.line_lens, writes room.decay_lens: distinct primes, none equal to a line's, in proportion to
		// the lines.
		static void design(const RoomAcoustics &acoustics, double sampleRate, RoomConfig &room);
		// What each decay all-pass must hold: the largest room at the lowest absorption.
		static void capacities(double sampleRate, int (&lengths)[ROOM_LINES]);
	};
}
