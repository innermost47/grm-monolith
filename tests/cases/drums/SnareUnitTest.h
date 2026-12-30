// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The snare unit under a membrane: switched off it changes nothing; it never acts back on the body; with no
	// air between them it stays silent (no thump from the strainer); struck, it rattles (far more energy above
	// RATTLE_HZ in the tail than the body alone) at any strainer tension; the rattle follows how the body moves,
	// not where it is listened to; and turning the strainer while it rings never clicks.
	class SnareUnitTest final : public TestCase
	{
	public:
		const char *name() const override { return "SnareUnit"; }
		bool run() override;
	};
}
