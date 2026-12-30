// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The instrument's own Bessel functions (Apple's library has none) against Abramowitz & Stegun's tables
	// and the zeros the membrane's modes are built on.
	class BesselTest final : public TestCase
	{
	public:
		const char *name() const override { return "Bessel"; }
		bool run() override;
	};
}
