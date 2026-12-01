// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Sequencer steps must land on the exact sample of their musical position, from the very first
	// block after a start, a restart after stop, a relocation or a loop jump.
	class StepSchedulerTest final : public TestCase
	{
	public:
		const char *name() const override { return "StepScheduler"; }
		bool run() override;
	};
}
