// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The body of a singer: named vowels that ring where they should, a tube that carries, folds of another size on the same
	// note, and a voice that dies away as slowly as it is asked to.
	class VoiceBodyTest final : public TestCase
	{
	public:
		const char *name() const override { return "VoiceBody"; }
		bool run() override;
	};
}
