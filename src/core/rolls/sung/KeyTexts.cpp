// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/rolls/sung/KeyTexts.h"
#include <algorithm>
#include <utility>

namespace instrument
{
	void KeyTexts::set(int module, Shared text)
	{
		const auto m = static_cast<std::size_t>(module);
		live[m].store(text.get());
		texts[m].swap(text);
		if (text != nullptr)
			retired.push_back(std::move(text));
		retired.erase(std::remove_if(retired.begin(), retired.end(), [this](const Shared &old)
			{ return std::none_of(announced.begin(), announced.end(), [&](const auto &used) { return used.load() == old.get(); }); }), retired.end());
	}

	int KeyTexts::next(int module) const
	{
		const auto m = static_cast<std::size_t>(module);
		const int wanted = asked[m].load(), count = texts[m] != nullptr ? static_cast<int>(texts[m]->syllables.size()) : 0;
		const int found = wanted != NONE ? wanted : coming[m].load(std::memory_order_relaxed);
		return count == 0 ? NONE : found < count ? found : 0;
	}

	const KeyText *KeyTexts::acquire(int module)
	{
		auto &current = live[static_cast<std::size_t>(module)];
		auto &mine = announced[static_cast<std::size_t>(module)];
		const auto *text = current.load();
		for (;;)
		{
			mine.store(text);
			const auto *check = current.load();
			if (check == text)
				return text;
			text = check;
		}
	}

	void KeyTexts::tell(int module, int now, int next)
	{
		said[static_cast<std::size_t>(module)].store(now, std::memory_order_relaxed);
		if (coming[static_cast<std::size_t>(module)].exchange(next, std::memory_order_relaxed) > 0 && next == 0)
			rounds[static_cast<std::size_t>(module)].fetch_add(1, std::memory_order_relaxed);
	}
}
