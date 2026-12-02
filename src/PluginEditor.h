// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <vector>
#include <memory>
#include "style/Theme.hpp"
#include "widgets/Sequencer.hpp"
#include "widgets/ParamPanel.hpp"
#include "widgets/LfoComponent.hpp"
#include "widgets/LogoPanel.hpp"
#include "widgets/MixerPanel.h"
#include "widgets/PresetBar.h"
#include "widgets/Modal.h"
#include "services/UpdateChecker.h"

class GrmMonolithAudioProcessor;

class GrmMonolithPluginEditor : public juce::AudioProcessorEditor
{
public:
	GrmMonolithPluginEditor(GrmMonolithAudioProcessor& p);
	~GrmMonolithPluginEditor() override;

	void paint(juce::Graphics& g) override;
	void resized() override;

	// A newer release of the plugin, told in a dialog over the window (UpdateChecker finds it, once per host).
	void showUpdate(const instrument::Release& release);

private:
	GrmMonolithAudioProcessor& processor;
	static constexpr int PRESET_BAR_HEIGHT = 34;
	static constexpr int SEQUENCER_HEIGHT = 190;
	static constexpr int TOOLTIP_DELAY_MS = 400;

	StepSequencerComponent sequencerComponent;
	PresetBar presetBar;
	grm::CustomLookAndFeel customLookAndFeel;
	juce::VBlankAttachment vblankAttachment;
	juce::TooltipWindow tooltipWindow{this, TOOLTIP_DELAY_MS};
	juce::SharedResourcePointer<UpdateChecker> updates;
	std::unique_ptr<Modal> dialog, retiredDialog; // the dialog shown; one closed, freed at the next frame

	const Palette palette{};

	struct Column
	{
		juce::String title;
		juce::Component container;
		std::unique_ptr<ParamPanel> mainPanel;
		std::vector<std::unique_ptr<LfoComponent>> lfoPanels;
		std::unique_ptr<MixerPanel> mixerPanel;
		std::unique_ptr<LogoPanel> logoPanel;
	};

	std::vector<std::unique_ptr<Column>> columns;

	static StepSequencerComponent::ExciterAccess makeExciterAccess(juce::AudioProcessorValueTreeState& apvts);
	void buildColumnLayout();
	void updateLfoAnimations(double timestampSec);
	void updateMidiLabels();
	void refreshDialog();
	void showMidiLearnMenu(int paramIndex, juce::Component* target);

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithPluginEditor)
};