#pragma once
#include <JuceHeader.h>
#include <vector>
#include <memory>
#include "style/Theme.hpp"
#include "widgets/Sequencer.hpp"
#include "widgets/ParamPanel.hpp"
#include "widgets/LfoComponent.hpp"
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
	StepSequencerComponent sequencerComponent;
	grm::CustomLookAndFeel customLookAndFeel;
	juce::VBlankAttachment vblankAttachment;

	const Palette palette{};

	struct Column
	{
		juce::String title;
		juce::Component container;
		std::unique_ptr<ParamPanel> mainPanel;
		std::vector<std::unique_ptr<LfoComponent>> lfoPanels;
		std::unique_ptr<LogoPanel> logoPanel;
	};

	std::vector<std::unique_ptr<Column>> columns;

	void buildColumnLayout();
	void updateLfoAnimations(double timestampSec);
	void updateMidiLabels();
	void showMidiLearnMenu(int paramIndex, juce::Component* target);

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithPluginEditor)
};