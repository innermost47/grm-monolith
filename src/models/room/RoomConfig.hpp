// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/engine/CoreConstants.hpp"
#include "core/modules/PlaceConstants.hpp"
#include "models/room/ImageTap.hpp"
#include "models/room/LineLoss.hpp"
#include "models/room/ReflectionClass.hpp"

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
		// The spots sound may leave from: the first ones, up to the last that is taken.
		int spots = NUM_MODULES;
		// The direct sound of each: its travel time to the listener (samples), its spreading 1/r and what the air
		// takes on the way (DirectPathDesign).
		double direct_len[place::SPOTS] = {};
		double direct_gain[place::SPOTS] = {};
		LineLoss direct_loss[place::SPOTS] = {};
		// Its early reflections (EarlyReflectionDesign) and what one reflection from each kind of surface
		// takes from them.
		ImageTap images[place::SPOTS][ROOM_IMAGE_SOURCES] = {};
		LineLoss surface_loss[ROOM_SURFACE_COUNT] = {};
		// What the network's feed loses: the diffuse field's decay over the time the early reflections cover, so the
		// network carries the reflections that come after theirs (RoomLossDesign::designLateFeed).
		LineLoss late_loss = {};
		double wet = 0.0;
		bool heard = true; // false: the modules leave dry, at the level of their direct sound
		double width = 0.0;
	};
}
