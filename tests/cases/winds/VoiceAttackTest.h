// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// How a sung note begins, is struck again and ends: the breath grows, the folds take it. Nothing in it is steeper than the voice
	// itself, and a section is never quite together.
	class VoiceAttackTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceAttack"; }
		bool run() override;
	};
}
