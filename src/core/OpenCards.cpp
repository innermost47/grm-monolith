// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/OpenCards.h"
#include <algorithm>
#include <numeric>

namespace instrument
{
	unsigned OpenCards::open(unsigned on) const
	{
		std::array<int, place::PLAYED> order{};
		std::iota(order.begin(), order.end(), 0);
		const auto rank = [this](int p) { return choice(p).load() > FOLDED ? choice(p).load() : 0; };
		std::stable_sort(order.begin(), order.begin() + places, [&rank](int a, int b) { return rank(a) > rank(b); });
		unsigned shown = 0;
		int left = MOST;
		for (int i = 0; i < places && left > 0; ++i)
		{
			const int p = order[static_cast<std::size_t>(i)];
			if (rank(p) > 0 || (choice(p).load() == 0 && (on >> p & 1u) != 0))
			{
				shown |= 1u << p;
				--left;
			}
		}
		for (int p = 0; p < places && shown == 0; ++p)
			if (choice(p).load() != FOLDED)
				shown = 1u << p;
		return shown != 0 ? shown : 1u;
	}

	void OpenCards::unfold(int place, unsigned on)
	{
		choice(place).store(0);
		if ((on >> place & 1u) != 0 && isOpen(place, on))
			return; // its switch says so already
		int last = FOLDED;
		for (int p = 0; p < places; ++p)
			last = std::max(last, choice(p).load());
		choice(place).store(last + 1);
	}

	void OpenCards::fold(int place, unsigned on) { choice(place).store((on >> place & 1u) != 0 ? FOLDED : 0); }
}
