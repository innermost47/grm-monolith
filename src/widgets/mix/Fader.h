// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include "widgets/mix/PeakHold.h"
#include "widgets/knobs/ParamControl.h"
#include "models/mix/FaderScale.hpp"

// A level and what it lets through: standing up, a fader along its decibels with a stereo meter on the same scale and the
// highest point held; lying down where there is no height, the two bars and the mark of the fader over them.
class Fader final : public ParamControl
{
public:
	using Peaks = std::function<std::array<float, 2>()>; // amplitudes, 1 at full scale
	Fader(UiContext &context, const juce::String &parameterId, juce::Colour accent, Peaks peaks);

	juce::Slider &getSlider() { return slider; }
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	static constexpr int STANDING_FROM = 60; // px
	bool standing() const { return getHeight() >= STANDING_FROM; }
	void frame(double elapsedSeconds) override;
	juce::Rectangle<int> captionBounds() const override { return {}; }
	juce::Rectangle<float> travel() const; // what the middle of the cap runs along
	void paintStanding(juce::Graphics &g) const;
	void paintLying(juce::Graphics &g) const;
	float share() const; // of the travel, from silence
	juce::Colour capColour() const;

	Peaks read;
	std::array<PeakHold, 2> sides;
	bool clips = false;
	const bool decibels; // of the parameter; else an amplitude
	const instrument::FaderScale scale;
	juce::Slider slider;
	juce::AudioProcessorValueTreeState::SliderAttachment link;
};
