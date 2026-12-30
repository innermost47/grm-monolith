// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <cstdint>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// Which of its instruments each module plays, by number (ModuleInstruments), in one word that threads can hand to each other.
	struct Lineup
	{
		std::array<std::uint8_t, NUM_MODULES> of{};

		static Lineup at(std::uint32_t packed)
		{
			Lineup all;
			for (auto &one : all.of)
			{
				one = static_cast<std::uint8_t>(packed & 0xffu);
				packed >>= 8;
			}
			return all;
		}
		std::uint32_t packed() const
		{
			std::uint32_t word = 0;
			for (std::size_t m = of.size(); m-- > 0;)
				word = word << 8 | of[m];
			return word;
		}
		int number(int module) const { return of[static_cast<std::size_t>(module)]; }
		bool operator==(const Lineup &other) const { return of == other.of; }
		bool operator!=(const Lineup &other) const { return !(*this == other); }
	};
	static_assert(NUM_MODULES <= 4, "a module has a byte of the word");
}
