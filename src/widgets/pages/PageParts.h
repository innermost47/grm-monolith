// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/knobs/Segments.h"

// A page that is too short for all it holds shows it in parts: their names stand side by side at the top, one part is in sight.
class PageParts
{
public:
	// What stays together: its name, the px it takes at least, and those of its title, which goes when it is alone in its part.
	struct Block
	{
		juce::String name;
		int height = 0, title = 0;
	};
	using Part = std::vector<int>; // the blocks it shows, one under the other

	PageParts(juce::Component &owner, juce::Colour colour) : page(owner), lit(colour) {}
	std::function<void()> onTurn; // another part was asked for

	// Takes the names' place from the top of the area, and gives the part in sight, as large as the rest of it allows.
	Part offer(const std::vector<Block> &blocks, juce::Rectangle<int> &area);
	void remember(std::atomic<int> &position) { saved = &position; }
	void hide(); // the page shows everything
	void hold(const juce::String &block); // is under the hand as the page is cut
	bool isShown() const { return tabs != nullptr; }

	static int roomIn(int height) { return height - HEIGHT - GAP; } // px left to a part

private:
	static constexpr int HEIGHT = 34, GAP = 8;
	static std::vector<Part> pack(const std::vector<Block> &blocks, int room);
	juce::Component &page;
	const juce::Colour lit;
	juce::StringArray names;
	std::unique_ptr<Segments> tabs;
	std::atomic<int> *saved = nullptr;
	int wanted = 0; // the block that was asked for, wherever it stands when the height changes
	std::vector<juce::String> firsts; // of each part
};
