// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The instruments that ring because another one is played: there once for all its notes, heard, and never running away.
	class AnsweringTest final : public TestCase
	{
	public:
		const char *name() const override { return "Answering"; }
		bool run() override;
	};
}
