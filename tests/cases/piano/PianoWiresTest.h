// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The strings of a piano away from it: on any body, flat or curved bridge, in any matter, under any hand. On its own table and
	// in steel, a piano sounds to the bit as it did before its strings could leave it.
	class PianoWiresTest final : public TestCase
	{
	public:
		const char *name() const override { return "PianoWires"; }
		bool run() override;
	};
}
