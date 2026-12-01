// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "TestRunner.h"
#include <cstdio>

namespace grmtest
{
	void TestRunner::add(std::unique_ptr<TestCase> test)
	{
		tests.push_back(std::move(test));
	}

	bool TestRunner::runAll()
	{
		int failures = 0;
		for (auto &test : tests)
		{
			std::printf("\n=== %s ===\n", test->name());
			const bool passed = test->run();
			std::printf("--- %s: %s\n", test->name(), passed ? "PASSED" : "FAILED");
			if (!passed)
				++failures;
		}

		std::printf("\n%s (%d/%zu test cases passed)\n", failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED",
					static_cast<int>(tests.size()) - failures, tests.size());
		return failures == 0;
	}
}
