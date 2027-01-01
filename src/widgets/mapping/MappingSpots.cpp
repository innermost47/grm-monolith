// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingSpots.h"

void MappingSpots::sweep()
{
	entries.erase(std::remove_if(entries.begin(), entries.end(), [](const auto &one) { return one.on == nullptr; }), entries.end());
}

void MappingSpots::add(juce::Component &on, instrument::MappingTarget target, Area area)
{
	if (entries.size() >= enough)
	{
		sweep();
		enough = juce::jmax(enough, 2 * entries.size());
	}
	for (auto &one : entries)
		if (one.on == &on && one.target == target)
		{
			one.area = std::move(area);
			return;
		}
	entries.push_back({&on, target, std::move(area)});
}

std::vector<MappingSpots::Spot> MappingSpots::in(juce::Component &over)
{
	sweep();
	std::vector<Spot> seen;
	for (const auto &one : entries)
	{
		if (!over.isParentOf(one.on) || !one.on->isShowing())
			continue;
		const auto whole = one.area ? one.area() : one.on->getLocalBounds();
		auto area = whole;
		juce::Component *at = one.on;
		for (; at != &over && !area.isEmpty(); at = at->getParentComponent()) // what each part around it lets through
			area = at->getParentComponent()->getLocalArea(at, area.getIntersection(at->getLocalBounds()));
		if (!area.isEmpty() && 2 * area.getWidth() >= whole.getWidth() && 2 * area.getHeight() >= whole.getHeight())
			seen.push_back({one.on, area.getIntersection(over.getLocalBounds()), one.target});
	}
	return seen;
}
