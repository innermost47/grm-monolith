// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The syllables of tabla players: a note, a stroke, in the cycle of the bar.
	class BolTest final : public TestCase
	{
	public:
		const char *name() const override { return "Bol"; }
		bool run() override;
	};
}
