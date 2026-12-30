// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/knobs/ParamControl.h"

// What this module gives and takes by sympathy: one bar for each other module, pulled sideways.
class ListensPanel final : public juce::Component
{
public:
	ListensPanel(UiContext &context, int module);
	~ListensPanel() override;
	void resized() override;
	static constexpr int heightFor(int modules) { return 28 + (modules - 1) * ROW; }

private:
	class Tie;
	static constexpr int ROW = 34;
	std::vector<std::unique_ptr<Tie>> ties;
	juce::Label title;
};
