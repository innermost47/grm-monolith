// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every factory preset names real parameters with in-range values, solves, and plays a finite,
	// audible sound that never reaches full scale.
	class PresetTest final : public TestCase
	{
	public:
		const char *name() const override { return "Preset"; }
		bool run() override;
	};
}
