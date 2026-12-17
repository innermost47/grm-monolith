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
#include "widgets/PatternSelector.h"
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
	// The Standalone's space bar plays and stops, as in a DAW (the editor takes the keyboard there only).
	bool keyPressed(const juce::KeyPress& key) override;
	void parentHierarchyChanged() override;

	// A newer release of the plugin, told in a dialog over the window (UpdateChecker finds it, once per host).
	void showUpdate(const instrument::Release& release);
	// Shows a dialog over the window, in place of the one shown (freed at the next frame, never from its button).
	void presentDialog(std::unique_ptr<Modal> shown);
	void requestStandaloneClose(std::function<void()> finish);

private:
	GrmMonolithAudioProcessor& processor;
	static constexpr int MIN_EDITOR_HEIGHT = 822;
	static constexpr int PRESET_BAR_HEIGHT = 34;
	static constexpr int LOGO_WIDTH = 300;
	static constexpr int TOP_BAR_MARGIN = 2; // aligned with the columns' outer edges
	static constexpr float MIXER_HEIGHT = 185.0f;
	static constexpr int SEQUENCER_HEIGHT = 190;
	static constexpr int TOOLTIP_DELAY_MS = 400;
	static constexpr double MIDI_LEARN_BLINK_INTERVAL_MS = 700.0;

	StepSequencerComponent sequencerComponent;
	PatternSelector patternSelector;
	PresetBar presetBar;
	LogoPanel logo{"GRM Monolith"};
	grm::CustomLookAndFeel customLookAndFeel;
	juce::VBlankAttachment vblankAttachment;
	juce::TooltipWindow tooltipWindow{this, TOOLTIP_DELAY_MS};
	juce::SharedResourcePointer<UpdateChecker> updates;
	std::unique_ptr<Modal> dialog, retiredDialog; // the dialog shown; one closed, freed at the next frame

	const Palette palette{};
	bool midiLearnActive = false;
	bool midiLearnBlinkOn = true;
	double midiLearnBlinkChangedAtMs = 0.0;

	struct Column
	{
		juce::String title;
		juce::Component container;
		std::vector<std::unique_ptr<ParamPanel>> panels; // top to bottom
		std::vector<std::unique_ptr<LfoComponent>> lfoPanels;
		std::unique_ptr<MixerPanel> mixerPanel; // at the bottom, at its own height
	};

	std::vector<std::unique_ptr<Column>> columns;

	static StepSequencerComponent::ExciterAccess makeExciterAccess(juce::AudioProcessorValueTreeState& apvts);
	void buildColumnLayout();
	void updateLfoAnimations(double timestampSec);
	void showModulation(const juce::String &paramId, juce::Slider &slider, double timestampSec);
	void updateMidiLabels();
	void refreshDialog();
	void showMidiLearnMenu(int paramIndex, juce::Component* target);

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithPluginEditor)
};
