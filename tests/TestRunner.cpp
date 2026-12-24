// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TestRunner.h"
#include <algorithm>
#include <cstdio>

namespace grmtest
{
	void TestRunner::add(std::unique_ptr<TestCase> test)
	{
		tests.push_back(std::move(test));
	}

	void TestRunner::select(const std::string &commaSeparatedNames)
	{
		size_t start = 0;
		while (start <= commaSeparatedNames.size())
		{
			const size_t end = std::min(commaSeparatedNames.find(',', start), commaSeparatedNames.size());
			if (end > start)
				selection.push_back(commaSeparatedNames.substr(start, end - start));
			start = end + 1;
		}
	}

	bool TestRunner::selected(const char *name) const
	{
		return selection.empty() || std::find(selection.begin(), selection.end(), name) != selection.end();
	}

	bool TestRunner::runAll()
	{
		int failures = 0;
		int ran = 0, missing = 0;
		for (const auto &name : selection)
			if (std::none_of(tests.begin(), tests.end(), [&](const auto &test) { return name == test->name(); }))
			{
				std::printf("[FAIL] no test is called %s\n", name.c_str());
				++missing;
			}
		for (auto &test : tests)
		{
			if (!selected(test->name()))
				continue;
			++ran;
			std::printf("\n=== %s ===\n", test->name());
			const bool passed = test->run();
			std::printf("--- %s: %s\n", test->name(), passed ? "PASSED" : "FAILED");
			if (!passed)
				++failures;
		}

		std::printf("\n%s (%d/%d test cases passed)\n", failures + missing == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
					ran - failures, ran);
		return failures + missing == 0;
	}
}
