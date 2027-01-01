// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <cmath>
#include <JuceHeader.h>

// Tune is measured in semitones. Each drag stops at the next octave so the user must release and click again to continue.
class TuneSlider final : public juce::Slider
{
public:
	TuneSlider() : juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox)
	{
		getProperties().set(juce::Identifier("octaveTune"), true);
	}

	void mouseDown(const juce::MouseEvent &event) override
	{
		stoppedAtOctave = false;
		juce::Slider::mouseDown(event);
	}

	void mouseUp(const juce::MouseEvent &event) override
	{
		juce::Slider::mouseUp(event);
		stoppedAtOctave = false;
	}

	double snapValue(double attemptedValue, juce::Slider::DragMode dragMode) override
	{
		if (dragMode == juce::Slider::notDragging)
			return attemptedValue;
		if (stoppedAtOctave)
			return stopValue;

		const double currentValue = getValue();
		const double direction = attemptedValue - currentValue;
		if (std::abs(direction) < 1.0e-9)
			return attemptedValue;

		const double octave = direction > 0.0
			? (std::floor(currentValue / SEMITONES_PER_OCTAVE) + 1.0) * SEMITONES_PER_OCTAVE
			: (std::ceil(currentValue / SEMITONES_PER_OCTAVE) - 1.0) * SEMITONES_PER_OCTAVE;
		const double captureEdge = octave - std::copysign(OCTAVE_CAPTURE_RADIUS_SEMITONES, direction);
		const bool reachedStop = direction > 0.0 ? attemptedValue >= captureEdge : attemptedValue <= captureEdge;
		if (reachedStop && octave >= getMinimum() && octave <= getMaximum())
		{
			stoppedAtOctave = true;
			stopValue = octave;
			return stopValue;
		}

		return attemptedValue;
	}

private:
	static constexpr double SEMITONES_PER_OCTAVE = 12.0;
	static constexpr double OCTAVE_CAPTURE_RADIUS_SEMITONES = 1.0;
	double stopValue = 0.0;
	bool stoppedAtOctave = false;
};
