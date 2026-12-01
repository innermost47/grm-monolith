// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include <cstdio>
#include <cstring>
#include "GoldenRenderTest.h"
#include "support/ScenarioCatalog.h"

int main(int argc, char **argv)
{
	const bool record = argc > 1 && std::strcmp(argv[1], "--record") == 0;

	grmtest::GoldenRenderTest goldenTest(
		grmtest::GoldenStore(GRM_GOLDEN_DIR),
		record ? grmtest::GoldenRenderTest::Mode::Record : grmtest::GoldenRenderTest::Mode::Compare);

	const bool passed = goldenTest.run(grmtest::ScenarioCatalog::build());
	std::printf("\n%s\n", passed ? "ALL TESTS PASSED" : "TESTS FAILED");
	return passed ? 0 : 1;
}
