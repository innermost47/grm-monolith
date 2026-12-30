// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/knobs/AnalogSwitch.h"
#include "widgets/projects/ProjectFlow.h"
#include "widgets/home/RecentLine.h"
#include "widgets/home/StartCard.h"

// To start a project, or to find one again.
class HomeProjects final : public juce::Component
{
public:
	explicit HomeProjects(ProjectFlow &flow);
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	ProjectFlow &flow;
	std::vector<std::unique_ptr<StartCard>> starts;
	std::vector<std::unique_ptr<RecentLine>> recent;
	juce::TextButton open{"Open a file"};
	AnalogSwitch asLeft;
	juce::Rectangle<int> title, leftText, empty;
};
