// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/PageParts.h"
#include "models/window/ui.hpp"

std::vector<PageParts::Part> PageParts::pack(const std::vector<Block> &blocks, int room)
{
	std::vector<Part> parts;
	int taken = 0;
	for (int i = 0; i < static_cast<int>(blocks.size()); ++i)
	{
		const auto &block = blocks[static_cast<std::size_t>(i)];
		const int alone = !parts.empty() && parts.back().size() == 1 ? blocks[static_cast<std::size_t>(parts.back().front())].title : 0; // which it needs again
		const int more = block.title + block.height;
		if (!parts.empty() && taken + alone + more <= room)
		{
			parts.back().push_back(i);
			taken += alone + more;
			continue;
		}
		parts.push_back({i});
		taken = block.height;
	}
	return parts;
}

PageParts::Part PageParts::offer(const std::vector<Block> &blocks, juce::Rectangle<int> &area)
{
	const auto parts = pack(blocks, roomIn(area.getHeight()));
	juce::StringArray told;
	int chosen = 0;
	if (wanted == 0 && saved != nullptr)
		wanted = saved->load();
	firsts.clear();
	for (std::size_t p = 0; p < parts.size(); ++p)
	{
		juce::StringArray held;
		for (const int block : parts[p])
		{
			const auto &name = blocks[static_cast<std::size_t>(block)].name;
			held.add(name);
			if (wanted != 0 && ui::tabKey(name) == wanted)
				chosen = static_cast<int>(p);
		}
		firsts.push_back(held[0]);
		held.removeEmptyStrings();
		told.add(held.joinIntoString(", "));
	}
	if (tabs == nullptr || told != names)
	{
		names = told;
		tabs = std::make_unique<Segments>("Parts", names);
		tabs->setLit(lit, juce::Colour(ui::palette().obsidian));
		tabs->onChoose = [this](int index)
		{
			wanted = ui::tabKey(firsts[static_cast<std::size_t>(index)]);
			if (saved != nullptr)
				saved->store(wanted);
			onTurn();
		};
		page.addAndMakeVisible(*tabs);
	}
	tabs->choose(chosen, false);
	tabs->setBounds(area.removeFromTop(HEIGHT));
	area.removeFromTop(GAP);
	return parts[static_cast<std::size_t>(chosen)];
}

void PageParts::hold(const juce::String &block)
{
	if (!isShown())
		wanted = ui::tabKey(block);
}

void PageParts::hide()
{
	tabs.reset();
	names.clear();
}
