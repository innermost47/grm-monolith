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
#include "widgets/SvgPanel.hpp"
#include "widgets/LogoPanel.hpp"

class GrmMonolithAudioProcessor;

class GrmMonolithPluginEditor : public juce::AudioProcessorEditor
{
public:
	GrmMonolithPluginEditor(GrmMonolithAudioProcessor& p);
	~GrmMonolithPluginEditor() override;

	void paint(juce::Graphics& g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent& e) override;

private:
	GrmMonolithAudioProcessor& processor;
	juce::MidiKeyboardComponent keyboard;
	grm::CustomLookAndFeel customLookAndFeel;
	StepSequencerComponent sequencerComponent;

	const Palette palette{};

	struct ParamControl
	{
		int paramIndex = -1;
		juce::String paramId;
		juce::String baseName;
		std::unique_ptr<juce::Label> label;
		std::unique_ptr<juce::Component> control;
		std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> comboAttach;
		std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> buttonAttach;
	};

	struct Column
	{
		juce::String title;
		juce::Component container;
		std::unique_ptr<ParamPanel> mainPanel;
		std::unique_ptr<LfoComponent> lfoPanel;
		std::unique_ptr<SvgPanel> svgPanel;
		std::unique_ptr<juce::Component> bottomPanel;
	};

	enum class BlockKind
	{
		ComboFull,
		ComboPair,
		BoolPair,
		SliderPair,
		LfoGrid
	};

	struct LayoutBlock
	{
		BlockKind kind = BlockKind::ComboFull;
		int height = 0;
		ParamControl* first = nullptr;
		ParamControl* second = nullptr;
		ParamControl* third = nullptr;
		ParamControl* fourth = nullptr;
	};

	std::vector<std::unique_ptr<Column>> columns;
	std::unique_ptr<juce::GenericAudioProcessorEditor> fallbackEditor;
	juce::VBlankAttachment vblankAttachment;
	bool useColumns = false;

	void buildColumnLayout();
	void showMidiLearnMenu(int paramIndex, juce::Component* target);
	void updateMidiLabels();
	void updateLfoAnimations(double timestampSec);

	void layoutBottomPanels(juce::Rectangle<int>& bounds);

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithPluginEditor)
};