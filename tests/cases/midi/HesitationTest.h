// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A soft touch is never quite sure of itself: its strokes differ and what it holds trembles, on every instrument, without ever
	// losing a note. A firm one does exactly what it means.
	class HesitationTest final : public TestCase
	{
	public:
		const char *name() const override { return "Hesitation"; }
		bool run() override;
	};
}
