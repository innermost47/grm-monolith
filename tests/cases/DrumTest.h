// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Hand drums: loaded heads against the published modes, and what the keys do to them.
	class DrumTest final : public TestCase
	{
	public:
		const char *name() const override { return "Drum"; }
		bool run() override;
	};
}
