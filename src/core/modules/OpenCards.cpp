// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/OpenCards.h"
#include <algorithm>
#include <numeric>

namespace instrument
{
	unsigned OpenCards::open() const
	{
		std::array<int, place::PLAYED> order{};
		std::iota(order.begin(), order.end(), 0);
		if (places > MOST)
		{
			const auto rank = [this](int p) { return choice(p).load(); };
			std::stable_sort(order.begin(), order.begin() + places, [&rank](int a, int b) { return rank(a) > rank(b); });
		}
		unsigned shown = 0;
		int left = MOST;
		for (int i = 0; i < places && left > 0; ++i)
		{
			const int p = order[static_cast<std::size_t>(i)];
			if (choice(p).load() != FOLDED)
			{
				shown |= 1u << p;
				--left;
			}
		}
		return shown != 0 ? shown : 1u;
	}

	void OpenCards::unfold(int place)
	{
		int last = FOLDED;
		for (int p = 0; p < places; ++p)
			last = std::max(last, choice(p).load());
		choice(place).store(last + 1);
	}

	void OpenCards::fold(int place) { choice(place).store(FOLDED); }
}
