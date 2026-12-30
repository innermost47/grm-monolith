// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/projects/ProjectStarts.h"

// What a new project may start from: its name, and what is in it.
class StartCard final : public juce::Button
{
public:
	explicit StartCard(const instrument::ProjectStart &start);

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
	const instrument::ProjectStart &start;
};
