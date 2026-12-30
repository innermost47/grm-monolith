// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include <atomic>
#include <future>
#include <thread>
#include <type_traits>
#include <vector>
#include "support/reference/TestPart.h"

namespace grmtest
{
	// The same work on each of count things, several at once: what each gives, in their order. Never for what measures a time.
	template <typename Work>
	auto sideBySide(int count, Work &&work)
	{
		using Result = std::decay_t<decltype(work(0))>;
		std::vector<Result> results(static_cast<std::size_t>(count));
		std::atomic<int> next{0};
		std::vector<std::future<void>> hands;
		const int most = TestPart::current().hands > 0 ? TestPart::current().hands : std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 8);
		for (int hand = 0; hand < std::min(most, count); ++hand)
			hands.push_back(std::async(std::launch::async, [&]
			{
				for (int i = next++; i < count; i = next++)
					results[static_cast<std::size_t>(i)] = work(i);
			}));
		for (auto &hand : hands)
			hand.get();
		return results;
	}
}
