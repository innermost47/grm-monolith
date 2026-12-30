// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Sympathetic coupling: a tuned body must take far more energy than a detuned one, the coupling must act
	// both ways, and every pair of bodies must stay stable at full strength.
	class SympathyTest final : public TestCase
	{
	public:
		const char *name() const override { return "Sympathy"; }
		bool run() override;
	};
}
