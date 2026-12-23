// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <cmath>

namespace ui
{
	// The room a line of text takes, in whole pixels.
	inline int textWidth(const juce::Font &font, const juce::String &text) { return static_cast<int>(std::ceil(juce::GlyphArrangement::getStringWidth(font, text))); }
}
