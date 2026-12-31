// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The notes that are held under a melody: by their keys, or with whoever plays.
	class DroneTest final : public TestCase
	{
	public:
		const char *name() const override { return "Drone"; }
		bool run() override;
	};
}
