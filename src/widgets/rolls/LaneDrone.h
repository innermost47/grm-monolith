// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <vector>
#include "core/strings/StringSetConstants.hpp"
#include "widgets/shell/UiContext.h"

// A tanpura that plays by itself, in place of the steps of its lane: a ribbon for each string, as wide as the string sounds,
// that runs from the right with time. What is seen is what was heard, even while another view was there.
class LaneDrone final : public juce::Component, private FrameClock::Listener
{
public:
	LaneDrone(UiContext &context, int module);
	~LaneDrone() override;

	float level(int string) const { return now[static_cast<std::size_t>(string)]; } // 0 still .. 1
	void paint(juce::Graphics &g) override;

private:
	static constexpr int STRINGS = instrument::courses::TANPURA_COUNT;
	using Levels = std::array<float, STRINGS>;
	void frame(double elapsedSeconds) override;
	float line(int string) const; // y, the highest string at the top
	juce::Path ribbon(int string) const;

	UiContext &ui;
	const int module;
	int columns() const; // that fit
	std::vector<Levels> past; // one for each column, round and round, more than any lane shows
	std::size_t head = 0;	  // the latest
	Levels now{}, most{};	  // the most since the last column
	double due = 0.0;		  // columns, not yet reached
	bool moving = false;
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(LaneDrone)
};
