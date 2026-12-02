// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every body's modes against its reference: Bessel zeros, free-free beam, Kirchhoff plate, bell partials,
	// air columns, Peterson & Barney formants; the GRM solution against the bodies' own laws.
	class TopologyTest final : public TestCase
	{
	public:
		const char *name() const override { return "Topology"; }
		bool run() override;
	};
}
