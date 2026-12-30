// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// The rhythm of a musician comes into the one of those who follow him: his figure, his pulse, the moment he stops dead.
	class FeelMirrorTest : public TestCase
	{
	public:
		const char *name() const override { return "FeelMirror"; }
		bool run() override;
	};
}
