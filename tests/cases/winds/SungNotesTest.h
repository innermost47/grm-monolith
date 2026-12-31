// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A singer goes from one note to the next, tied or not, near or far: the voice never clicks on the way.
	class SungNotesTest final : public TestCase
	{
	public:
		const char *name() const override { return "SungNotes"; }
		bool run() override;
	};
}
