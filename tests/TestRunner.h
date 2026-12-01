// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "TestCase.h"

namespace grmtest
{
	class TestRunner
	{
	public:
		void add(std::unique_ptr<TestCase> test);
		bool runAll();

	private:
		std::vector<std::unique_ptr<TestCase>> tests;
	};
}
