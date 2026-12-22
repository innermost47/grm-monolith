// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/Look.hpp"
#include "../models/MusicianPose.hpp"

// Who plays a module, in one of the ways a project may choose: a player with their instrument, or an abstract figure. All of
// them say the same true things: the air in the lungs, what sounds, whether the module is on. None moves by itself.
class CharacterSketch
{
public:
	static void paint(juce::Graphics &g, juce::Rectangle<float> area, int character, const ui::MusicianPose &pose);
	static const juce::StringArray &names(); // in the order of CharacterId
	static juce::Rectangle<float> bodyOf(juce::Rectangle<float> area); // the place it takes in this area
};
