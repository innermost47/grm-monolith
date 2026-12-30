// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/finish/TakeMeasurer.h"
#include <algorithm>
#include "core/recording/finish/TakeLeveller.h"

namespace instrument
{
	void TakeMeasurer::ask(const TakeRecipe &recipe, const TakeShape &shape)
	{
		{
			const std::lock_guard lock(guard);
			asked.erase(std::remove_if(asked.begin(), asked.end(), [&](const Ask &one) { return one.recipe.take == recipe.take; }), asked.end());
			asked.push_back({recipe, shape});
			if (reading == recipe.take)
				drop.store(true);
		}
		if (!isThreadRunning())
			startThread(juce::Thread::Priority::low);
		notify();
	}

	void TakeMeasurer::forget(const juce::File &take)
	{
		const auto isRead = [&]
		{
			const std::lock_guard lock(guard);
			asked.erase(std::remove_if(asked.begin(), asked.end(), [&](const Ask &one) { return one.recipe.take == take; }), asked.end());
			found.erase(std::remove_if(found.begin(), found.end(), [&](const Answer &one) { return one.take == take; }), found.end());
			if (reading != take)
				return false;
			drop.store(true);
			return true;
		};
		while (isRead())
			juce::Thread::sleep(1);
	}

	std::optional<TakeMeasurer::Answer> TakeMeasurer::answer()
	{
		const std::lock_guard lock(guard);
		if (found.empty())
			return {};
		auto first = std::move(found.front());
		found.pop_front();
		return first;
	}

	void TakeMeasurer::run()
	{
		while (!threadShouldExit())
		{
			std::optional<Ask> now;
			{
				const std::lock_guard lock(guard);
				if (!asked.empty())
				{
					now = std::move(asked.front());
					asked.pop_front();
					reading = now->recipe.take;
					drop.store(false);
				}
			}
			if (!now)
			{
				wait(-1);
				continue;
			}
			const auto levels = TakeLeveller::find(now->recipe, [this] { return !drop.load() && !threadShouldExit(); });
			const std::lock_guard lock(guard);
			reading = juce::File();
			if (levels.known && !drop.load())
				found.push_back({now->recipe.take, now->shape, levels});
		}
	}
}
