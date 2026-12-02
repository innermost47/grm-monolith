// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Snare wires: engaging them on a still head is silent (no thump), a struck head then rattles (far more
	// energy above RATTLE_HZ in the tail than without wires) at any strainer tension, and the output stays finite.
	class SnareWiresTest final : public TestCase
	{
	public:
		const char *name() const override { return "SnareWires"; }
		bool run() override;
	};
}
