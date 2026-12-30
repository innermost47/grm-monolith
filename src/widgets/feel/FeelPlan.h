// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "core/engine/CoreConstants.hpp"
#include "core/mix/InputConstants.hpp"
#include "models/feel/FeelSeat.hpp"

// How the Feel view shares its room. With enough of it, everything stands in rings round the flower: the modules, then the inputs. Else the
// flower stays in sight at the left and the same blocks scroll beside it.
class FeelPlan
{
public:
	FeelPlan(int width, int height);

	bool round = false;
	juce::Rectangle<int> flower; // in the page
	juce::Rectangle<int> window; // of the board, in the page
	int boardHeight = 0;
	std::vector<juce::Path> cards; // on the board, as all that follows
	std::array<FeelSeat, instrument::NUM_MODULES> modules;
	std::array<FeelSeat, instrument::input::COUNT> inputs;
	std::array<juce::Rectangle<int>, 2> manner, habits;

private:
	void ring(float width, float height);
	void column(int width, int height);
};
