// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include "core/modules/PlaceConstants.hpp"

namespace instrument
{
	// Overview layout is independent of which modules sound.
	class OpenCards
	{
	public:
		static constexpr int MOST = 4;
		// Of each place: 0 open by default, FOLDED by hand, above it opened by hand, the last one the highest.
		using Choices = std::array<std::atomic<int>, place::PLAYED>;
		static constexpr int FOLDED = 1;

		OpenCards(Choices &kept, int howMany) : choices(kept), places(howMany) {}

		// One bit per visible card.
		unsigned open() const;
		bool isOpen(int place) const { return (open() >> place & 1u) != 0; }
		// When there is no room left, the one opened by hand longest ago gives its own, after those that no hand opened.
		void unfold(int place);
		void fold(int place);

	private:
		std::atomic<int> &choice(int place) const { return choices[static_cast<std::size_t>(place)]; }

		Choices &choices;
		const int places;
	};
}
