// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/Segments.h"
#include "widgets/mapping/LampList.h"
#include "widgets/mapping/MappingList.h"
#include "widgets/mapping/MappingMenu.h"

// At the side of the window, which lives on: what every control moves, how far and which way, and how the pads are lit.
class MappingPanel final : public juce::Component
{
public:
	explicit MappingPanel(UiContext &context);
	~MappingPanel() override; // nothing waits any more

	static constexpr int WIDTH = 336;
	void follow(double elapsedSeconds);
	void reveal(const instrument::MappingTarget &target);
	bool giveUp(); // false when no control was to be replaced
	std::function<void()> onClose;
	std::function<void(const instrument::MappingTarget &)> onPoint; // the mouse is on one of its lines

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	enum Side { Links, Lights };
	void show(Side side);
	void replace(int control); // the next one that is heard takes its place
	juce::String said() const;

	UiContext &ui;
	IconButton close{ui::IconId::cross, "Close the mapping"};
	MappingMenu menu;
	Segments sides{"Mapping side", {"Links", "Pad lights"}};
	MappingList list;
	LampList lamps;
	juce::TextButton forget{"Forget them all"};
	juce::Rectangle<int> words;
	juce::String told;
	int replaced = -1;
	unsigned replacedAt = 0, heardAt = 0;
	double quiet = 1e9; // s, since a control moved
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MappingPanel)
};
