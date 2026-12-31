// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The first instants of a flute: air comes into the pipe, then the note takes it. Nothing plucks it.
	class FluteAttackTest final : public TestCase
	{
	public:
		const char *name() const override { return "FluteAttack"; }
		bool run() override;
	};
}
