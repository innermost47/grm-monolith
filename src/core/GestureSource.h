// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/GestureFrame.hpp"

namespace instrument
{
	// Gestures played on the sequencer's voice (curves of a phrase, later the answers of FEEL). Audio thread.
	class GestureSource
	{
	public:
		virtual ~GestureSource() = default;
		// The knobs `module` moves at this musical position; those it does not move keep the player's setting.
		virtual void gestures(int module, double ppq, GestureFrame &frame) const = 0;
	};
}
