// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/shell/UiContext.h"
#include "models/midi/MappingTarget.hpp"

// What a control moves, in the words of the window, and the values of a parameter.
class MappingNames
{
public:
	static juce::String of(const UiContext &ui, const instrument::MappingTarget &target); // "Alpha, Position"
	static instrument::MappingTarget knob(const juce::String &parameterId);
	static int moduleOf(const instrument::MappingTarget &target); // -1 for what belongs to none
	static juce::String value(const UiContext &ui, int parameter, float share); // of its travel
	static std::optional<float> read(const UiContext &ui, int parameter, const juce::String &typed);
	static float stepOf(int parameter); // the least that is worth a pull
};
