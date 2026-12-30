// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>

namespace ui
{
	// 0:42, 1:02:07, and the tenths while it runs.
	inline juce::String takeClock(double seconds, bool tenths = false)
	{
		const auto all = static_cast<juce::int64>(juce::jmax(0.0, seconds) * 10.0 + 1.0e-6), whole = all / 10;
		const auto two = [](juce::int64 n) { return juce::String(n).paddedLeft('0', 2); };
		auto text = whole >= 3600 ? juce::String(whole / 3600) + ":" + two(whole / 60 % 60) : juce::String(whole / 60);
		text << ":" << two(whole % 60);
		return tenths ? text + "." + juce::String(all % 10) : text;
	}
}
