// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <string>

namespace grmtest
{
	// A long test looks at many cases that do not depend on each other: run as several programs, each one takes its part of them
	// ("--part 2/4"). Without a word, one program looks at them all, with half of the processor.
	struct TestPart
	{
		int part = 0, of = 1;
		std::string about; // only the cases whose name holds this ("--about m1_size"), or one of these ("draw 57,|draw 91,"), all of them when empty
		int hands = 0;	   // how many of them at once ("--hands 4"), 0 for half of the processor
		bool thorough = false; // every case there is ("--thorough", an hour or more), not only those that tell most
		bool holds(int place) const { return place % of == part; }
		bool looksAt(const std::string &name) const
		{
			for (std::size_t from = 0;;)
			{
				const auto to = about.find('|', from);
				if (name.find(about.substr(from, to - from)) != std::string::npos)
					return true;
				if (to == std::string::npos)
					return false;
				from = to + 1;
			}
		}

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
