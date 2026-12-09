// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/CoreConstants.hpp"
#include "models/LineLoss.hpp"

namespace instrument
{
	struct RoomConfig
	{
		// Set by the solver (RoomGeometry); until then the network is silent (no loss gain, no length).
		int line_lens[ROOM_LINES] = {};
		// Each line's loss per pass, never above ROOM_MAX_LOOP_GAIN_DB at any frequency.
		LineLoss loss[ROOM_LINES] = {};
		// Each line's decay all-pass: its inner delay (RoomDecayDiffusion) and what that delay loses per pass.
		int decay_lens[ROOM_LINES] = {};
		LineLoss decay_loss[ROOM_LINES] = {};
		double diffuser_gain[ROOM_DIFFUSERS] = {};
		// Each module's direct sound: its travel time to the listener (samples), its spreading 1/r and what the air
		// takes on the way (DirectPathDesign).
		double direct_len[NUM_MODULES] = {};
		double direct_gain[NUM_MODULES] = {};
		LineLoss direct_loss[NUM_MODULES] = {};
		double wet = 0.0;
	};
}
