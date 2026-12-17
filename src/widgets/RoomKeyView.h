// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "core/CoreConstants.hpp"

class GrmMonolithAudioProcessor;

// Normalised log distance from the listener (top) to each module's wall (bottom).
class RoomKeyView final : public juce::Component
{
public:
	explicit RoomKeyView(juce::AudioProcessorValueTreeState &state);
	void updateNotes(const GrmMonolithAudioProcessor &processor);
	void paint(juce::Graphics &) override;
	void mouseMove(const juce::MouseEvent &) override;
	void mouseExit(const juce::MouseEvent &) override;
	static constexpr int HEIGHT = 56;

private:
	juce::Rectangle<float> plot() const;
	juce::Point<float> point(int module, double note) const;
	float depth = 0.0f;
	float phaseDegrees = 0.0f;
	int probe = -1;
	float notes[instrument::NUM_MODULES][instrument::VOICE_POOL_SIZE + 1];
	juce::ParameterAttachment depthLink, phaseLink;
};
