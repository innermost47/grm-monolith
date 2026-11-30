// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "../models/ui.hpp"
#include "../style/Theme.hpp"

class LfoComponent : public juce::Component
{
public:
	LfoComponent(juce::AudioProcessorValueTreeState& apvts, const juce::String& prefix)
	{
		waveCombo.addItem("Sine", 1);
		waveCombo.addItem("Triangle", 2);
		waveCombo.addItem("Saw", 3);
		waveCombo.addItem("Square", 4);
		waveCombo.addItem("Chaos", 5);
		waveAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, prefix + "lfo_wave", waveCombo);
		addAndMakeVisible(waveCombo);
		waveLabel.setText("LFO Wave", juce::dontSendNotification);
		waveLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		waveLabel.setJustificationType(juce::Justification::centredLeft);
		addAndMakeVisible(waveLabel);

		targetCombo.addItem("None", 1);
		targetCombo.addItem("Tension", 2);
		targetCombo.addItem("Loss", 3);
		targetCombo.addItem("Shape Z", 4);
		targetCombo.addItem("Pickup", 5);
		targetAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, prefix + "lfo_target", targetCombo);
		addAndMakeVisible(targetCombo);
		targetLabel.setText("LFO Target", juce::dontSendNotification);
		targetLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		targetLabel.setJustificationType(juce::Justification::centredLeft);
		addAndMakeVisible(targetLabel);

		rateSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		rateSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		rateAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_rate", rateSlider);
		addAndMakeVisible(rateSlider);
		rateLabel.setText("LFO Rate", juce::dontSendNotification);
		rateLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		rateLabel.setJustificationType(juce::Justification::centred);
		addAndMakeVisible(rateLabel);

		depthSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
		depthSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
		depthAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, prefix + "lfo_depth", depthSlider);
		addAndMakeVisible(depthSlider);
		depthLabel.setText("LFO Depth", juce::dontSendNotification);
		depthLabel.setFont(juce::FontOptions(11.0f, juce::Font::bold));
		depthLabel.setJustificationType(juce::Justification::centred);
		addAndMakeVisible(depthLabel);
	}

	void paint(juce::Graphics& g) override
	{
		g.setColour(juce::Colour(45, 45, 50));
		g.drawLine(4.0f, 0.0f, (float)getWidth() - 4.0f, 0.0f, 1.0f);
	}

	void resized() override
	{
		auto bounds = getLocalBounds().reduced(6, 4);
		float halfW = (bounds.getWidth() - 4.0f) * 0.5f;

		auto colA = bounds.removeFromLeft(halfW);
		bounds.removeFromLeft(4.0f);

		auto waveArea = colA.removeFromTop(36.0f);
		waveLabel.setBounds(waveArea.removeFromTop(14.0f));
		waveCombo.setBounds(waveArea);

		colA.removeFromTop(4.0f);
		auto targetArea = colA.removeFromTop(36.0f);
		targetLabel.setBounds(targetArea.removeFromTop(14.0f));
		targetCombo.setBounds(targetArea);

		auto colB = bounds;
		auto rateArea = colB.removeFromTop(54.0f);
		rateLabel.setBounds(rateArea.removeFromTop(14.0f));
		rateSlider.setBounds(rateArea);

		colB.removeFromTop(4.0f);
		auto depthArea = colB.removeFromTop(54.0f);
		depthLabel.setBounds(depthArea.removeFromTop(14.0f));
		depthSlider.setBounds(depthArea);
	}

private:
	juce::ComboBox waveCombo, targetCombo;
	juce::Slider rateSlider, depthSlider;
	juce::Label waveLabel, targetLabel, rateLabel, depthLabel;
	std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> waveAttach, targetAttach;
	std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> rateAttach, depthAttach;
};