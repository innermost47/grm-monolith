// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "VuMeter.h"

class GrmMonolithAudioProcessor;

class MixerPanel : public juce::Component
{
public:
	MixerPanel(juce::AudioProcessorValueTreeState& apvts, GrmMonolithAudioProcessor& p);

	void paint(juce::Graphics& g) override;
	void resized() override;
	void updateMeters();
	// The knobs an LFO may modulate (the pans), with their parameter ids.
	std::vector<std::pair<juce::String, juce::Slider *>> modulatableSliders() const;

private:
	GrmMonolithAudioProcessor& processor;
	ui::Palette palette;

	struct ChannelStrip
	{
		juce::String name;
		juce::Colour colour;
		std::unique_ptr<juce::Slider> fader;
		std::unique_ptr<juce::Slider> panKnob;
		std::unique_ptr<VuMeter> meter;
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Label> panLabel;
		juce::String panId;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> faderAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> panAttach;
	};

	std::vector<std::unique_ptr<ChannelStrip>> channels;
	std::unique_ptr<ChannelStrip> masterChannel;
};

