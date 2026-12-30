// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/dice/AssemblyDraw.h"
#include <iterator>
#include "core/piano/HammerConstants.hpp"
#include "core/strings/PluckConstants.hpp"
#include "core/strings/StringSetConstants.hpp"
#include "core/strings/bridge/TableWoods.h"

namespace instrument
{
	namespace
	{
		// What strings are really made of. The others stay in the menu.
		constexpr int MATTERS[]{courses::AS_BUILT, MATERIAL_STEEL, MATERIAL_BRASS, MATERIAL_BELL_BRONZE, MATERIAL_NYLON, MATERIAL_GUT, MATERIAL_SILK};
		// A string is plucked more often than struck, and struck more often than bowed.
		constexpr int GESTURES[]{ExciterPluck, ExciterPluck, ExciterPluck, ExciterStrike, ExciterStrike, ExciterBow};
		constexpr double BOWED = 0.09, STRUCK = 0.12; // along the string: a violin's bow, a piano's hammer
		constexpr double SYMPATHY = 0.3;			  // how often an instrument that has no sympathetic strings gets some
	}

	Assembly AssemblyDraw::draw(Dice &dice)
	{
		const auto among = [&dice](int first, int count) { return std::uniform_int_distribution<int>(first, count - 1)(dice); };
		Assembly out;
		out.strings = among(GenericStrings + 1, StringSetCount);
		out.matter = MATTERS[among(0, static_cast<int>(std::size(MATTERS)))] + 1;
		out.body = among(BodyNone + 1, BodyKindCount);
		out.table = among(0, TableWoods::Count);
		out.bridge = among(0, BridgeKindCount);
		out.exciter = GESTURES[among(0, static_cast<int>(std::size(GESTURES)))];
		const auto &built = courses::INSTRUMENTS[out.strings];
		switch (out.exciter)
		{
		case ExciterPluck:
			out.tool = among(0, pluck::Count);
			out.place = built.exciter == ExciterPluck ? built.place : DEFAULT_STRIKE_POSITION;
			break;
		case ExciterStrike:
			out.tool = among(0, static_cast<int>(std::size(hammer::TOOLS)));
			out.place = STRUCK;
			break;
		default: out.place = BOWED;
		}
		out.sympathy = courses::hasChikari(static_cast<StringSet>(out.strings)) || std::bernoulli_distribution(SYMPATHY)(dice);
		return out;
	}
}
