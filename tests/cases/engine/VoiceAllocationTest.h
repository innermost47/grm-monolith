// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Voices: the sequencer only excites its track's module, stealing a voice does not click, the damper
	// shortens released notes, and a held note is never cut after a fixed time.
	class VoiceAllocationTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceAllocation"; }
		bool run() override;
	};
}
