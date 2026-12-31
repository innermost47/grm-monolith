// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "TestCase.h"

namespace grmtest
{
	// A throat with folds in slices: in tune for a man, a woman and a child, an octave below under slack ventricular folds, rough when the rim
	// above is drawn in, at rest without breath, and the same to the last bit on every processor.
	class ThroatTest final : public TestCase
	{
	public:
		const char *name() const override { return "Throat"; }
		bool run() override;
	};
}
