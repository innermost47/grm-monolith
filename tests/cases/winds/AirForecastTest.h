// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The breaths written over a phrase, and the air foreseen under them, against what the engine's lungs do.
	class AirForecastTest final : public TestCase
	{
	public:
		const char *name() const override { return "AirForecast"; }
		bool run() override;
	};
}
