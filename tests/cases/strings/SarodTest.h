// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Four strings stopped without frets: published gauges, a slide along one string, and the drone strings.
	class SarodTest final : public TestCase
	{
	public:
		const char *name() const override { return "Sarod"; }
		bool run() override;
	};
}
