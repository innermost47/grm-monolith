// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Everything the audio thread does (model exchange, model updates, notes, sequencer triggers of every
	// exciter, rendering with every LFO target active) must perform zero heap allocations.
	class RealtimeAllocationTest final : public TestCase
	{
	public:
		const char *name() const override { return "RealtimeAllocation"; }
		bool run() override;
	};
}
