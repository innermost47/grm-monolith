// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The ways to play a track: a drone drawn as one line, what happens on it, the cycle of a tanpura, and the way from one to
	// another, which loses nothing.
	class RollsTest final : public TestCase
	{
	public:
		const char *name() const override { return "Rolls"; }
		bool run() override;
	};
}
