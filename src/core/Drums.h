// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/BodyModuleParams.hpp"

namespace instrument
{
	// What the keys mean to a module that is a drum (DrumId on the membrane).
	class Drums
	{
	public:
		// Without key tracking the keys are strokes on one head, which every stroke shares.
		static bool playsStrokes(const BodyModuleParams &params);
		static bool answers(const BodyModuleParams &params, int key);
		static DrumStroke stroke(const BodyModuleParams &params, int key);
		static const DrumStroke &strokeAt(int drum, int semitone);
	};
}
