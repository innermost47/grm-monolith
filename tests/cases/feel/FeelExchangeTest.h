// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A phrase stops dead: who answers, when, with which rhythm, and how the floor goes back to the one who asked.
	class FeelExchangeTest : public TestCase
	{
	public:
		const char *name() const override { return "FeelExchange"; }
		bool run() override;
	};
}
