// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A producer thread publishes millions of values while a consumer thread reads them:
	// every consumed value must be complete (never torn) and strictly newer than the previous one.
	class TripleBufferStressTest final : public TestCase
	{
	public:
		const char *name() const override { return "TripleBufferStress"; }
		bool run() override;
	};
}
