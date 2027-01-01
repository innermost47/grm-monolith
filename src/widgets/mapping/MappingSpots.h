// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <vector>
#include "models/midi/MappingTarget.hpp"

// Where the window shows what a controller can move. Each part says it once; the parts that are gone are forgotten.
class MappingSpots
{
public:
	struct Spot
	{
		juce::Component *on = nullptr;
		juce::Rectangle<int> area; // in it
		instrument::MappingTarget target;
	};
	using Area = std::function<juce::Rectangle<int>()>;
	void add(juce::Component &on, instrument::MappingTarget target, Area area = {}); // all of it without an area; `area` lives as long as `on`
	// Those that can be seen in `over` and are parts of it, where they are in it.
	std::vector<Spot> in(juce::Component &over);

private:
	struct Entry
	{
		juce::Component::SafePointer<juce::Component> on;
		instrument::MappingTarget target;
		Area area;
	};
	void sweep();
	std::vector<Entry> entries;
	std::size_t enough = 256; // entries, before those that are gone are looked for
};
