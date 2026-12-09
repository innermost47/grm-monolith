// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The accurate cascade graphic equalizer meets its targets at the band centres: a zigzag (the hardest case of
	// Valimaki & Ramo 2019, Fig. 2) and the loss of a real room line.
	class GraphicEqualizerTest final : public TestCase
	{
	public:
		const char *name() const override { return "GraphicEqualizer"; }
		bool run() override;
	};
}
