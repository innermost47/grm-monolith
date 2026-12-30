// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room must be left/right symmetric: a centred source stays centred, and a source panned
	// to one side comes out as far on that side as its mirror image does on the other.
	class RoomStereoBalanceTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomStereoBalance"; }
		bool run() override;
	};
}
