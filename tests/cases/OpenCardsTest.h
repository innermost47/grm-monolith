// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Which modules show their whole card: those that are on, never more than four side by side, always one, and a hand may choose
	// otherwise. Read with the six places that will be played, and kept with the session.
	class OpenCardsTest final : public TestCase
	{
	public:
		const char *name() const override { return "OpenCards"; }
		bool run() override;
	};
}
