// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>
#include "TestCase.h"

namespace grmtest
{
	class MeendTest final : public TestCase
	{
	public:
		// `wav`: optional listening copy of a rising, then a pre-pulled descending, meend.
		explicit MeendTest(const char *wav) : wavPath(wav ? wav : "") {}
		const char *name() const override { return "Meend"; }
		bool run() override;

	private:
		std::string wavPath;
	};
}
