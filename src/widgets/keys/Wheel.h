// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <cmath>

// What a wheel tells, or two fingers on a pad. The pad sends a notch in many small parts, and all of them count.
class Wheel
{
public:
	static double notches(float delta) { return delta / NOTCH; }
	// How many times closer, for what comes `perNotch` closer at each notch.
	static double closer(float delta, double perNotch) { return std::pow(perNotch, notches(delta)); }

	// Whole steps, for what has no halves: a notch makes one, its parts are kept until they do.
	int steps(const juce::MouseWheelDetails &wheel)
	{
#if JUCE_MAC
		if (!wheel.isSmooth) // it says which wheels have notches, and gives them any size
			return wheel.deltaY > 0.0f ? 1 : wheel.deltaY < 0.0f ? -1 : 0;
#endif
		const double now = notches(wheel.deltaY);
		if (std::abs(now) >= NEARLY)
		{
			kept = 0.0;
			return juce::roundToInt(now);
		}
		kept = now * kept < 0.0 ? now : kept + now; // turning back starts again
		const int whole = static_cast<int>(kept + std::copysign(ROUNDING, kept));
		kept -= whole;
		return whole;
	}

private:
	static constexpr double NOTCH = 60.0 / 256.0; // the delta JUCE gives for one
	static constexpr double NEARLY = 0.8;		  // of a notch: some systems tell a little less
	static constexpr double ROUNDING = 1e-6;	  // ten tenths make a whole
	double kept = 0.0;
};
