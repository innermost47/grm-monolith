// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Each module's direct sound: it arrives r/c later, at 1/r, through what the air takes along r (ISO 9613-1), and
	// its source never stands outside the room.
	class DirectPathTest final : public TestCase
	{
	public:
		const char *name() const override { return "DirectPath"; }
		bool run() override;
	};
}
