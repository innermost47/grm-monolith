// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

// Where each thing that is written on a key of the piano stands, from its foot up: its own name, the letter of the computer that plays it,
// the tab of the drone it starts, then what it is to a mouth. Each takes its height from what is left, so that none is over another.
class KeyMarks
{
public:
	struct Wanted
	{
		bool black = false, name = false, letter = false, tab = false;
	};
	KeyMarks(juce::Rectangle<float> key, Wanted wanted);

	juce::Rectangle<float> name, letter, tab; // empty when they are not wanted
	juce::Rectangle<float> rest;			  // what is left over them, from the top of the key
	juce::Rectangle<float> sign(float height) const; // of a vowel, at the foot of the rest: on one line along the white keys
private:
	juce::Rectangle<float> whole;
	bool isBlack;
};
