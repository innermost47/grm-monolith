// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "RoomModeWatcher.h"
#include "../models/ui.hpp"
#include "../style/Theme.hpp"
#include "MixerKnob.h"
#include "VuMeter.h"

class GrmMonolithAudioProcessor;

class MixerPanel : public juce::Component
{
public:
	MixerPanel(juce::AudioProcessorValueTreeState& apvts, GrmMonolithAudioProcessor& p);

	void paint(juce::Graphics& g) override;
	void resized() override;
	void updateMeters();
	// The knobs an LFO may modulate (a module's place in the room: pan, distance), with their parameter ids.
	std::vector<std::pair<juce::String, juce::Slider *>> modulatableSliders() const;

	juce::TextButton *outputButton(int module) const { return channels[static_cast<size_t>(module)]->output.get(); }

private:
	static constexpr float OUTPUT_HEIGHT = 14.0f;
	GrmMonolithAudioProcessor& processor;
	ui::Palette palette;

	struct ChannelStrip
	{
		juce::String name;
		juce::Colour colour;
		std::unique_ptr<juce::Slider> fader;
		std::unique_ptr<VuMeter> meter;
		std::unique_ptr<juce::Label> label;
		// In a host: whether the module's own output carries the room.
		std::unique_ptr<juce::TextButton> output;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> outputAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> faderAttach;
		// Where the module stands in the room, under its fader.
		std::vector<std::unique_ptr<MixerKnob>> place;
	};

	std::vector<std::unique_ptr<ChannelStrip>> channels;
	std::unique_ptr<ChannelStrip> masterChannel;
	std::unique_ptr<RoomModeWatcher> roomMode;
};

