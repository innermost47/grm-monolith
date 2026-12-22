// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Sets of small bells: where they sound, and that each collision rings one of them.
	class JingleTest final : public TestCase
	{
	public:
		const char *name() const override { return "Jingle"; }
		bool run() override;
	};
}
