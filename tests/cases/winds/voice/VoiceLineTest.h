// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Whoever sings words goes from note to note in a curve, as muscles do, and opens a fine vibrato late.
	class VoiceLineTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceLine"; }
		bool run() override;
	};
}
