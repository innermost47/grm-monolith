// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/OpenCardsTest.h"
#include <cstdio>
#include "core/OpenCards.h"
#include "core/ViewMemory.h"

namespace grmtest
{
	using namespace instrument;

	bool OpenCardsTest::run()
	{
		bool ok = true;
		const auto check = [&ok](bool passed, const char *what)
		{
			std::printf("    [%s] %s\n", passed ? "ok" : "FAIL", what);
			ok &= passed;
		};
		constexpr int SIX = 6;
		static_assert(place::PLAYED == SIX);
		ViewState view;
		OpenCards cards(view.cards, SIX);

		check(cards.open(0b000101) == 0b000101, "a module that is on is open, one that is off is folded");
		check(cards.open(0b111111) == 0b001111, "four at the most, the first ones");
		check(cards.open(0) == 0b000001, "always one");

		cards.unfold(1, 0b000101);
		check(cards.open(0b000101) == 0b000111, "a hand opens one that is off");
		cards.fold(1, 0b000101);
		check(cards.open(0b000101) == 0b000101, "and folds it again");
		cards.fold(0, 0b000101);
		check(cards.open(0b000101) == 0b000100, "a hand folds one that is on");
		cards.fold(2, 0b000101);
		check(cards.open(0b000101) == 0b000010, "with every module that sounds folded, another is open");
		cards.unfold(0, 0b000101);
		cards.unfold(2, 0b000101);
		check(cards.open(0b000101) == 0b000101 && cards.open(0b000100) == 0b000100, "opened again, they follow their switches as before");

		// Six that sound: the fifth takes the room of the last one no hand opened, then of the one opened longest ago.
		constexpr unsigned ALL = 0b111111;
		cards.unfold(5, ALL);
		check(cards.open(ALL) == 0b100111, "a fifth takes the room of the last one");
		cards.unfold(4, ALL);
		cards.unfold(3, ALL);
		cards.unfold(0, ALL);
		check(cards.open(ALL) == 0b111001, "those a hand opened stay");
		cards.unfold(2, ALL);
		cards.unfold(1, ALL);
		check(cards.isOpen(1, ALL) && cards.isOpen(2, ALL) && !cards.isOpen(5, ALL), "the one opened longest ago gives its room");

		const auto kept = ViewMemory::toXml(view);
		ViewState again;
		ViewMemory::fromXml(*kept, again);
		check(OpenCards(again.cards, SIX).open(ALL) == cards.open(ALL), "a session keeps them");
		return ok;
	}
}
