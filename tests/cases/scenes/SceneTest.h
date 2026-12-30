// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The scene bank (ticket P): 4 banks of 16 scenes named A1 to D16; copy, paste, clone and clear; the grid's
	// edits change the edited scene only; a session keeps every edited scene and the edited
	// scene, and a session from before the bank is read into A1. In the scenes' MIDI mode a held key from C1
	// starts its scene at the next bar line, the last one pressed first, and let go stops it at once; in the notes'
	// mode the edited scene plays whatever the keys do. A track has as many bars as wanted: one is added, repeated or
	// removed without touching the others, and what is launched starts at the next bar, not at the end of the scene.
	class SceneTest final : public TestCase
	{
	public:
		const char *name() const override { return "Scene"; }
		bool run() override;
	};
}
