// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Steps drawn at random (MelodyDraw): in their scale whatever its root, mostly by small steps round their centre, on the strong
	// places of the bar, home at the end; a question and its answer share their rhythm, a mode is told by its own note, a drum plays its
	// deepest strokes on the bar. Its rhythms are those of the world, it changes the rhythm or the notes alone, and it answers another track or
	// goes along with it. Every meter has its melody, and a session keeps the key.
	class MelodyDrawTest final : public TestCase
	{
	public:
		const char *name() const override { return "MelodyDraw"; }
		bool run() override;
	};
}
