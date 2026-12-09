// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Each module's early reflections: its image sources arrive after their path, at 1/r, losing sqrt(1 - alpha) at
	// each surface they meet, from their own direction; the network takes over with what the diffuse field has left
	// once they have passed.
	class EarlyReflectionsTest final : public TestCase
	{
	public:
		const char *name() const override { return "EarlyReflections"; }
		bool run() override;
	};
}
