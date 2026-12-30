// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room switched off and on again: dry sound, no click, no stale tail.
	class RoomSwitchTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomSwitch"; }
		bool run() override;
	};
}
