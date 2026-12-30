// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/engine/LoadTraceTest.h"
#include <cstdio>
#include <memory>
#include "core/engine/LoadTrace.h"

namespace grmtest
{
	bool LoadTraceTest::run()
	{
		using namespace instrument;
		bool ok = true;
		const auto check = [&](bool condition, const char *what)
		{
			std::printf("  [%s] %s\n", condition ? "ok" : "FAIL", what);
			ok &= condition;
		};
		const juce::TemporaryFile place;
		const auto folder = place.getFile();
		auto trace = std::make_unique<LoadTrace>(folder);
		constexpr double LASTS = 0.01;
		const auto push = [&](int count, double took, double gap)
		{
			for (int i = 0; i < count; ++i)
			{
				BlockLoad load;
				load.lasts = LASTS;
				load.took = took;
				load.gap = gap;
				load.notes = 3;
				trace->push(load);
			}
		};
		push(100, 0.2 * LASTS, LASTS);
		trace->write("Quiet", 0);
		check(!trace->file().existsAsFile(), "nothing is written while nothing is late");
		push(1, 0.9 * LASTS, LASTS);
		push(1, 0.2 * LASTS, 3.0 * LASTS);
		push(1, 0.2 * LASTS, 60.0); // the host had stopped
		trace->write("Late", 0);
		const auto late = trace->file().loadFileAsString();
		check(juce::StringArray::fromLines(late.trimEnd()).size() == 2, "a slow block and one asked too late are written");
		push(static_cast<int>(LoadTrace::SUMMARY_SECONDS / LASTS), 0.2 * LASTS, LASTS);
		trace->write("Didgeridoo", 5);
		const auto all = trace->file().loadFileAsString();
		check(all.contains("2 late of") && all.contains("up to 3 notes") && all.contains("outputs 5, Didgeridoo"), "then a summary with the sound");
		{
			LoadTrace::Block block(*trace, 480, 48000.0);
			block.notes(1);
		}
		std::printf("%s", all.toRawUTF8());
		folder.deleteRecursively();
		return ok;
	}
}
