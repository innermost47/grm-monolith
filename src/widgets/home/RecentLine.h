// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/projects/RecentProject.hpp"

// One project of the last times: its name, when, the view it was left on, the modules that have a body.
class RecentLine final : public juce::Button
{
public:
	explicit RecentLine(instrument::RecentProject project);
	const instrument::RecentProject &getProject() const { return project; }

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
	static juce::String when(juce::Time opened, juce::Time now);
	const instrument::RecentProject project;
};
