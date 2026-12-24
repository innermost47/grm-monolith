// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace grmtest
{
	// A long test looks at many cases that do not depend on each other: run as several programs, each one takes its part of them
	// ("--part 2/4"). Without a word, one program looks at them all.
	struct TestPart
	{
		int part = 0, of = 1;
		bool holds(int place) const { return place % of == part; }

		static TestPart &current()
		{
			static TestPart one;
			return one;
		}
		bool read(const std::string &text)
		{
			const auto slash = text.find('/');
			if (slash == std::string::npos)
				return false;
			part = std::stoi(text) - 1;
			of = std::stoi(text.substr(slash + 1));
			return of > 0 && part >= 0 && part < of;
		}
	};
}
