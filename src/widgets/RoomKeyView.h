// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <memory>
#include <vector>
#include "core/CoreConstants.hpp"
#include "models/RoomKeyShape.hpp"

class GrmMonolithAudioProcessor;

// Normalised log distance from the listener (top) to each module's wall (bottom).
class RoomKeyView final : public juce::Component, public juce::SettableTooltipClient
{
public:
	explicit RoomKeyView(juce::AudioProcessorValueTreeState &state);
	void updateNotes(const GrmMonolithAudioProcessor &processor);
	void paint(juce::Graphics &) override;
	void mouseMove(const juce::MouseEvent &) override;
	void mouseUp(const juce::MouseEvent &) override;
	void mouseExit(const juce::MouseEvent &) override;
	std::function<void()> onEdit; // a click asks for the settings of each module
	static constexpr int HEIGHT = 56;

private:
	juce::Rectangle<float> plot() const;
	juce::Point<float> point(int module, double note) const;
	float depth = 0.0f;
	float roomPhase = 0.0f;
	instrument::RoomKeyShape shapes[instrument::NUM_MODULES]; // each module's own phase
	void follow(juce::AudioProcessorValueTreeState &state, const juce::String &id, std::function<void(float)> store);
	int probe = -1;
	float notes[instrument::NUM_MODULES][instrument::RENDER_VOICES];
	std::vector<std::unique_ptr<juce::ParameterAttachment>> links;
};
