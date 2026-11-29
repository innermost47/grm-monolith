// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <vector>
#include <memory>
#include "style/Theme.hpp"
#include "widgets/Sequencer.hpp"

class GrmOpenLabsAudioProcessor;

class GrmOpenLabsPluginEditor : public juce::AudioProcessorEditor
{
public:
	GrmOpenLabsPluginEditor(GrmOpenLabsAudioProcessor& p);
	~GrmOpenLabsPluginEditor() override;

	void paint(juce::Graphics& g) override;
	void resized() override;

private:
	GrmOpenLabsAudioProcessor& processor;
	juce::MidiKeyboardComponent keyboard;
	grm::CustomLookAndFeel customLookAndFeel;
	StepSequencerComponent sequencerComponent;

	const Palette palette{};

	struct ParamControl
	{
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Component> control;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	struct Column
	{
		juce::String title;
		juce::Viewport viewport;
		juce::Component container;
		std::vector<std::unique_ptr<ParamControl>> controls;
	};

	std::vector<std::unique_ptr<Column>> columns;
	std::unique_ptr<juce::GenericAudioProcessorEditor> fallbackEditor;
	bool useColumns = false;

	void buildColumnLayout();

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmOpenLabsPluginEditor)
};