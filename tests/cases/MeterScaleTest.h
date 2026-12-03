// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The module meters read each module at the level it brings to the output, on the same scale as the master
	// meter: a default note never lights their clip lights.
	class MeterScaleTest final : public TestCase
	{
	public:
		const char *name() const override { return "MeterScale"; }
		bool run() override;
	};
}
