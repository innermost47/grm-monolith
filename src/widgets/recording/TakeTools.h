// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <vector>
#include "models/recording/TakeAct.hpp"
#include "widgets/knobs/Segments.h"
#include "widgets/recording/TakeTool.h"
#include "widgets/shell/IconButton.h"

namespace instrument
{
	class TakeSession;
}

// Under the take: hear it, change it, look at it. Each button says what can be done now.
class TakeTools final : public juce::Component
{
public:
	explicit TakeTools(instrument::TakeSession &session);
	void refresh();
	std::function<void()> onAct; // the keys go back to the take

	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct One
	{
		instrument::TakeAct act;
		std::unique_ptr<juce::Button> button;
		int width;
		bool lights; // it is on or off
	};
	juce::Button &add(instrument::TakeAct act, std::unique_ptr<juce::Button> button, int width, const juce::String &tip, bool lights = false);
	void rule(); // a line before the next one
	void press(instrument::TakeAct act);

	instrument::TakeSession &take;
	std::vector<One> tools;
	std::vector<std::size_t> rules, right; // before that one; those on the right
	std::vector<int> lines;				   // px
	Segments measure{"Measured in", {"Time", "Bars"}};
};
