// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A shaker's grains strike the shell with smooth contacts, not steps: the hiss far above the shell
	// (energy above HISS_HZ against the whole sound) stays low, while the shaker is still clearly heard.
	class ShakerTest final : public TestCase
	{
	public:
		const char *name() const override { return "Shaker"; }
		bool run() override;
	};
}
