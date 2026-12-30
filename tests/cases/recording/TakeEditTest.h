// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// What is made of a take: cut, silent, pasted, faded, undone. The recording itself never changes, what is heard is exactly what was
	// asked for, and no cut, loop or change under a take that plays is ever heard as a click or a hole.
	class TakeEditTest final : public TestCase
	{
	public:
		const char *name() const override { return "TakeEdit"; }
		bool run() override;
	};
}
