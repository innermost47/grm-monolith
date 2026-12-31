// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The air of a mouth, slice by slice: it rings where its resonances are, holds its breath behind shut lips and bursts when they
	// open, hisses against the teeth, stays quiet when it moves without breath, and never runs away whatever it is asked.
	class AirTubeTest final : public TestCase
	{
	public:
		const char *name() const override { return "AirTube"; }
		bool run() override;
	};
}
