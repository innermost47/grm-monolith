// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// Every choice parameter is drawn as a row of icons: each one needs exactly one icon per choice, and every
	// icon must be a drawable SVG (a 256-unit view box and a filled path) present in assets/icons.
	class ChoiceIconTest final : public TestCase
	{
	public:
		const char *name() const override { return "ChoiceIcon"; }
		bool run() override;
	};
}
