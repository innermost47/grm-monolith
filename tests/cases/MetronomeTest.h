// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The click falls on the sample of each beat, whatever the size of the blocks, higher on the first one; the bar and the
	// beat are counted as a musician does.
	class MetronomeTest final : public TestCase
	{
	public:
		const char *name() const override { return "Metronome"; }
		bool run() override;
	};
}
