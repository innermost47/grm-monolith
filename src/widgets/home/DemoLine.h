// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "models/projects/DemoSong.hpp"

// A song to play: a click puts it in the window. What it is, what is worth opening in it, where it comes from.
class DemoLine final : public juce::Button
{
public:
	explicit DemoLine(const instrument::DemoSong &song);

private:
	void paintButton(juce::Graphics &g, bool over, bool down) override;
	const instrument::DemoSong &song;
};
