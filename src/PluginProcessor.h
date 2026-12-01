// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include "Mailbox.hpp"
#include "SolverThread.hpp"
#include "models/model.hpp"
#include "core/engine.hpp"
#include "core/MidiLearn.hpp"
#include "widgets/Sequencer.hpp" 

class GrmMonolithAudioProcessor : public juce::AudioProcessor
{
public:
	GrmMonolithAudioProcessor();
	~GrmMonolithAudioProcessor() override;

	instrument::SequencerData& getSequencerData() { return sequencer; }
	MidiLearnManager& getMidiLearnManager() { return midiLearn; }

	void prepareToPlay(double sampleRate, int samplesPerBlock) override;
	void releaseResources() override;
	void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

	juce::AudioProcessorEditor* createEditor() override;
	bool hasEditor() const override { return true; }

	const juce::String getName() const override { return "GRM Open Labs"; }
	bool acceptsMidi() const override { return true; }
	bool producesMidi() const override { return false; }
	double getTailLengthSeconds() const override { return 0.0; }

	int getNumPrograms() override { return 1; }
	int getCurrentProgram() override { return 0; }
	void setCurrentProgram(int) override {}
	const juce::String getProgramName(int) override { return {}; }
	void changeProgramName(int, const juce::String&) override {}

	void getStateInformation(juce::MemoryBlock& destData) override;
	void setStateInformation(const void* data, int sizeInBytes) override;

	juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
	juce::MidiKeyboardState& getKeyboardState() { return keyboardState; }

	float getModulePeakL(int i) const { return engine.getModulePeakL(i); }
	float getModulePeakR(int i) const { return engine.getModulePeakR(i); }
	float getMasterPeakL() const { return engine.getMasterPeakL(); }
	float getMasterPeakR() const { return engine.getMasterPeakR(); }

private:
	juce::AudioProcessorValueTreeState apvts;
	grmg::Mailbox<instrument::Model> mailbox;
	std::unique_ptr<SolverThread> solver;
	instrument::Engine engine;
	juce::MidiKeyboardState keyboardState;
	instrument::SequencerData sequencer;
	MidiLearnManager midiLearn;
	double sequencerSampleCounter = 0.0;
	int lastProcessedStep = -1;

	static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GrmMonolithAudioProcessor)
};
