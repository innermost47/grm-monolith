// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "../models/MenuExtra.hpp"
#include "../models/MidiButton.hpp"
#include "IconButton.h"
#include "UiContext.h"

// What a right click offers on a button that a pad can press (instrument::midibutton): MIDI Learn, whether the pad latches it or holds
// it, and to forget the pad. The button that waits for its pad wears the mark of the window meanwhile (LearnMark).
class MidiButtonMenu
{
public:
	static void attach(UiContext &context, IconButton &button, int which);
	static void show(UiContext &context, juce::Component &target, juce::Rectangle<int> area, int which); // `area` of the target
	static MenuExtra extra(UiContext &context, juce::Component &target, juce::Rectangle<int> area, int which); // under another menu
	static juce::String tip(UiContext &context, int which); // after what the button does
};
