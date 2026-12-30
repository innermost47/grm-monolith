// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/modules/OpenCardsTest.h"
#include <cstdio>
#include "core/modules/OpenCards.h"
#include "core/projects/ViewMemory.h"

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

		check(cards.open() == 0b001111, "the first four are open by default");
		cards.unfold(5);
		check(cards.open() == 0b100111, "a fifth takes the room of the last one");
		cards.unfold(4);
		cards.unfold(3);
		cards.unfold(0);
		check(cards.open() == 0b111001, "those a hand opened stay");
		cards.unfold(2);
		cards.unfold(1);
		check(cards.isOpen(1) && cards.isOpen(2) && !cards.isOpen(5), "the one opened longest ago gives its room");

		cards.fold(1);
		check(!cards.isOpen(1), "a folded card stays out of the layout");
		const auto kept = ViewMemory::toXml(view);
		ViewState again;
		ViewMemory::fromXml(*kept, again);
		check(OpenCards(again.cards, SIX).open() == cards.open(), "a session keeps them");
		for (int p = 0; p < SIX; ++p)
			cards.fold(p);
		check(cards.open() == 1u, "even an all-folded session shows one card");
		return ok;
	}
}
