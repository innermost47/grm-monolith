// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Keytrack by the GRM network (ticket R1): every body still plays every note exactly, its dimensions follow
	// its instrument family as measured, the network reconciles a family with the body's law when they disagree,
	// and the whole map is solved fast enough for the solver thread.
	class NoteMapTest final : public TestCase
	{
	public:
		const char *name() const override { return "NoteMap"; }
		bool run() override;
	};
}
