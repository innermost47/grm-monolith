// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/mapping/MappingSpots.h"
#include "widgets/shell/UiContext.h"

// Over the window while the controllers are mapped: everything that can follow one is lit, what does already says which. A click makes it
// wait for the next control; anywhere else the window lives as usual.
class MappingVeil final : public juce::Component, public juce::SettableTooltipClient
{
public:
	MappingVeil(UiContext &context, juce::Component &window);

	void follow(); // at every frame
	void point(const instrument::MappingTarget &target); // the mouse is on it, in the panel
	std::function<void(const instrument::MappingTarget &)> onPick;

	void paint(juce::Graphics &g) override;
	bool hitTest(int x, int y) override { return spotAt({x, y}) != nullptr; }
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseMove(const juce::MouseEvent &e) override;
	void mouseExit(const juce::MouseEvent &) override { point({}); }

private:
	struct Shown
	{
		MappingSpots::Spot spot;
		juce::String control; // the first one that moves it, and how many others
		bool waits = false;
		bool operator==(const Shown &o) const { return spot.area == o.spot.area && spot.target == o.spot.target && control == o.control && waits == o.waits; }
	};
	const Shown *spotAt(juce::Point<int> position) const; // the smallest one
	juce::String controlOf(const instrument::MappingTarget &target) const;

	UiContext &ui;
	juce::Component &over;
	std::vector<Shown> spots;
	instrument::MappingTarget pointed;
	bool bright = true;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MappingVeil)
};
