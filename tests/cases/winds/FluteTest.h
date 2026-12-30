// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The flutes of the world: bores, published lengths, pitch, breath and even harmonics.
	class FluteTest final : public TestCase
	{
	public:
		const char *name() const override { return "Flute"; }
		bool run() override;
	};
}
