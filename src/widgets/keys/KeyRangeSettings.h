// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "widgets/knobs/ParamMenu.h"

// The part of the keyboard that plays one module: its first key, its last one, and the octave it sounds there.
class KeyRangeSettings final : public juce::Component
{
public:
	KeyRangeSettings(UiContext &context, int module);
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	ParamMenu low, high, octave;
};
