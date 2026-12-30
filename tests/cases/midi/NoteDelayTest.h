// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A module that answers its keys later: length, order, softness and the voice it shares.
	class NoteDelayTest final : public TestCase
	{
	public:
		const char *name() const override { return "NoteDelay"; }
		bool run() override;
	};
}
