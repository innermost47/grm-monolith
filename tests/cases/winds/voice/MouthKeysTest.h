// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The piano as a mouth, played finger by finger on the real engine: what is said, when, at which height, and what is left once the keys are up.
	class MouthKeysTest final : public TestCase
	{
	public:
		const char *name() const override { return "MouthKeys"; }
		bool run() override;
	};
}
