// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <string>
#include <vector>
#include "TestCase.h"

namespace grmtest
{
	class TestRunner
	{
	public:
		void add(std::unique_ptr<TestCase> test);
		// Runs only the test cases named here (comma-separated); an empty list runs them all.
		void select(const std::string &commaSeparatedNames);
		bool runAll();

	private:
		bool selected(const char *name) const;

		std::vector<std::unique_ptr<TestCase>> tests;
		std::vector<std::string> selection;
	};
}
