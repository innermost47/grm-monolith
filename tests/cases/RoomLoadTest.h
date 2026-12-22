// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The room's losses computed side by side are those of the same filters computed one after the other, and the
	// whole room weighs little.
	class RoomLoadTest final : public TestCase
	{
	public:
		const char *name() const override { return "RoomLoad"; }
		bool run() override;
	};
}
