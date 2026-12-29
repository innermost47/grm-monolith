// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The energy of the accompanists: it climbs with the phrase, breathes with it, keeps its momentum, then comes back to rest.
	class FeelEnergyTest final : public TestCase
	{
	public:
		const char *name() const override { return "FeelEnergy"; }
		bool run() override;
	};
}
