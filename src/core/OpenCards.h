// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/PlaceConstants.hpp"

namespace instrument
{
	// Which places show their whole card side by side, and which are folded into a column. A place that is switched on is open,
	// one that is off is folded, until a hand chooses otherwise. There is always one open, and never more than there is room for.
	class OpenCards
	{
	public:
		static constexpr int MOST = 4;
		// Of each place: 0 as its switch says, FOLDED by hand, above it opened by hand, the last one the highest.
		using Choices = std::array<std::atomic<int>, place::PLAYED>;
		static constexpr int FOLDED = 1;

		OpenCards(Choices &kept, int howMany) : choices(kept), places(howMany) {}

		// One bit each, as in `on`: those that are switched on.
		unsigned open(unsigned on) const;
		bool isOpen(int place, unsigned on) const { return (open(on) >> place & 1u) != 0; }
		// When there is no room left, the one opened by hand longest ago gives its own, after those that no hand opened.
		void unfold(int place, unsigned on);
		void fold(int place, unsigned on);

	private:
		std::atomic<int> &choice(int place) const { return choices[static_cast<std::size_t>(place)]; }

		Choices &choices;
		const int places;
	};
}
