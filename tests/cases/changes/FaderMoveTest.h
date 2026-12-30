// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A whole band plays: a drone blown, a sitar on the sequencer, a drum and a tanpura by itself, two of them in sympathy. A fader
	// moves, and nothing else is heard than its level.
	class FaderMoveTest final : public TestCase
	{
	public:
		const char *name() const override { return "FaderMove"; }
		bool run() override;
	};
}
