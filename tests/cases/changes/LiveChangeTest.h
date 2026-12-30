// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A setting changed while it sounds, or in silence: it never crackles, thumps nor runs away.
	class LiveChangeTest final : public TestCase
	{
	public:
		const char *name() const override { return "LiveChange"; }
		bool run() override;
	};
}
