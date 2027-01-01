// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/tongue/SoundShares.h"
#include <cstring>

namespace instrument
{
	const std::vector<SoundShare> &SoundShares::vowels()
	{
		static const std::vector<SoundShare> ALL{
			{"a", 0.861},
			{"i", 0.920},
			{"u", 0.876},
			{"e", 0.610},
			{"o", 0.605, "e"},
			{"\xc9\x9b", 0.374},
			{"\xc9\x94", 0.354, "\xc9\x9b"},
			{"\xc9\x99", 0.224},
			{"\xc9\xa8", 0.160},
			{"y", 0.058, "i"},
			{"\xc3\xb8", 0.031, "y"},
			{"\xc5\x93", 0.029, "\xc3\xb8"}};
		return ALL;
	}

	const std::vector<SoundShare> &SoundShares::nasals()
	{
		static const std::vector<SoundShare> ALL{
			{"\xc3\xa3", 0.173, "a"},
			{"\xc4\xa9", 0.179, "i"},
			{"\xc5\xa9", 0.164, "u"},
			{"\xc3\xb5", 0.114, "o"},
			{"\xe1\xba\xbd", 0.107, "e"}};
		return ALL;
	}

	const std::vector<SoundShare> &SoundShares::consonants()
	{
		static const std::vector<SoundShare> ALL{
			{"m", 0.965},
			{"k", 0.904},
			{"j", 0.899},
			{"n", 0.885},
			{"p", 0.859},
			{"t", 0.838},
			{"w", 0.822},
			{"l", 0.712},
			{"s", 0.707},
			{"b", 0.631, "p"},
			{"\xc5\x8b", 0.628, "n"},
			{"d", 0.579, "t"},
			{"\xc9\xa1", 0.567, "k"},
			{"h", 0.564},
			{"r", 0.452},
			{"f", 0.440},
			{"\xc9\xb2", 0.416, "n"},
			{"t \xca\x83", 0.403},
			{"\xca\x94", 0.375},
			{"\xca\x83", 0.366},
			{"z", 0.319, "s"},
			{"d \xca\x92", 0.272, "t \xca\x83"},
			{"v", 0.270, "f"},
			{"\xc9\xbe", 0.260},
			{"x", 0.190},
			{"\xca\x92", 0.158, "\xca\x83"},
			{"\xc9\xa3", 0.144, "x"}};
		return ALL;
	}

	double SoundShares::of(const char *signs)
	{
		for (const auto *all : {&vowels(), &nasals(), &consonants()})
			for (const auto &one : *all)
				if (std::strcmp(one.signs, signs) == 0)
					return one.share;
		return 0.0;
	}
}
