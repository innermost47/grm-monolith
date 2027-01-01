// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// How words are said: a nose that is shut behind a stop, a belly that lets go, a mouth that is ready, an l made during a g, a voice that comes
	// back after every consonant, whoever speaks and however hard.
	class SpeechMannerTest final : public TestCase
	{
	public:
		const char *name() const override { return "SpeechManner"; }
		bool run() override;
	};
}
