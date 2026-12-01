// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "models/Settings.hpp"

juce::AudioProcessorValueTreeState::ParameterLayout GrmMonolithAudioProcessor::createLayout()
{
	std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

	for (const auto& def : instrument::ParameterRegistry::definitions())
	{
		if (def.type == instrument::ParamType::Choice)
		{
			juce::StringArray choiceArray;
			for (const auto& c : def.choices)
				choiceArray.add(c);

			params.push_back(std::make_unique<juce::AudioParameterChoice>(
				juce::ParameterID(def.id, 1),
				def.name,
				choiceArray,
				(int)def.defaultValue));
		}
		else if (def.type == instrument::ParamType::Bool)
		{
			params.push_back(std::make_unique<juce::AudioParameterBool>(
				juce::ParameterID(def.id, 1),
				def.name,
				def.defaultValue >= 0.5f));
		}
		else
		{
			params.push_back(std::make_unique<juce::AudioParameterFloat>(
				juce::ParameterID(def.id, 1),
				def.name,
				juce::NormalisableRange<float>(def.min, def.max),
				def.defaultValue,
				def.unit));
		}
	}
	return { params.begin(), params.end() };
}

GrmMonolithAudioProcessor::GrmMonolithAudioProcessor()
	: AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
	apvts(*this, nullptr, "PARAMS", createLayout())
{
	solver = std::make_unique<instrument::SolverThread>(apvts, mailbox);
}

GrmMonolithAudioProcessor::~GrmMonolithAudioProcessor()
{
	solver.reset();
}

void GrmMonolithAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
	solver->setSampleRate(sampleRate);
	engine.prepare(sampleRate, samplesPerBlock);

	instrument::Settings initialSettings;
	for (const auto& def : instrument::ParameterRegistry::definitions())
		initialSettings.values[def.id] = *apvts.getRawParameterValue(def.id);

	instrument::Model initialModel;
	instrument::NetworkSolver::solve(initialSettings, sampleRate, initialModel);
	engine.updateModel(initialModel);
}

void GrmMonolithAudioProcessor::releaseResources() {}

void GrmMonolithAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
	juce::ScopedNoDenormals noDenormals;

	keyboardState.processNextMidiBuffer(midiMessages, 0, buffer.getNumSamples(), true);

	if (auto* newModel = mailbox.take())
		engine.updateModel(*newModel);

	for (const auto metadata : midiMessages)
	{
		auto msg = metadata.getMessage();
		midiLearn.processMidiMessage(msg, apvts);
		if (msg.isNoteOn())
			engine.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
		else if (msg.isNoteOff())
			engine.noteOff(msg.getNoteNumber());
	}

	double currentBpm = sequencer.bpm.load();
	bool dawIsPlaying = false;
	bool synced = false;

	if (auto* playHead = getPlayHead())
	{
		if (auto posOpt = playHead->getPosition())
		{
			auto pos = *posOpt;
			if (pos.getBpm().hasValue())
			{
				currentBpm = *pos.getBpm();
				sequencer.bpm.store(static_cast<float>(currentBpm));
			}

			dawIsPlaying = pos.getIsPlaying();

			if (sequencer.syncToHost.load() && pos.getPpqPosition().hasValue() && dawIsPlaying)
			{
				synced = true;
				double ppq = *pos.getPpqPosition();
				int step = static_cast<int>(std::floor(ppq / instrument::SEQ_STEP_IN_QUARTERS)) % instrument::SEQ_STEPS;
				if (step < 0) step += instrument::SEQ_STEPS;

				if (step != lastProcessedStep)
				{
					lastProcessedStep = step;
					sequencer.currentStep.store(step);

					for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
					{
						if (!sequencer.tracks[t].mute.load() && sequencer.tracks[t].steps[step].gate.load())
						{
							float vel = sequencer.tracks[t].steps[step].velocity.load();
							int excType = sequencer.tracks[t].exciterType.load();
							int note = sequencer.tracks[t].steps[step].note.load();
							engine.triggerSequencerModule(t, excType, note, vel);
						}
					}
				}
			}
		}
	}

	bool shouldPlay = sequencer.isPlaying.load() || dawIsPlaying;

	if (shouldPlay)
	{
		if (!sequencer.syncToHost.load() || !synced)
		{
			double samplesPerStep = (getSampleRate() * instrument::SECONDS_PER_MINUTE) / (currentBpm * instrument::SEQ_STEPS_PER_QUARTER);
			sequencerSampleCounter += buffer.getNumSamples();

			if (sequencerSampleCounter >= samplesPerStep)
			{
				sequencerSampleCounter = std::fmod(sequencerSampleCounter, samplesPerStep);
				int nextStep = (sequencer.currentStep.load() + 1) % instrument::SEQ_STEPS;
				sequencer.currentStep.store(nextStep);

				for (int t = 0; t < instrument::SEQ_TRACKS; ++t)
				{
					if (!sequencer.tracks[t].mute.load() && sequencer.tracks[t].steps[nextStep].gate.load())
					{
						float vel = sequencer.tracks[t].steps[nextStep].velocity.load();
						int excType = sequencer.tracks[t].exciterType.load();
						int note = sequencer.tracks[t].steps[nextStep].note.load();
						engine.triggerSequencerModule(t, excType, note, vel);
					}
				}
			}
		}
	}
	else
	{
		sequencerSampleCounter = 0.0;
		sequencer.currentStep.store(-1);
		lastProcessedStep = -1;
	}

	buffer.clear();
	engine.render(buffer);
}

juce::AudioProcessorEditor* GrmMonolithAudioProcessor::createEditor()
{
	return new GrmMonolithPluginEditor(*this);
}

void GrmMonolithAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
	auto state = apvts.copyState();
	std::unique_ptr<juce::XmlElement> xml(state.createXml());
	midiLearn.saveToXml(*xml);
	sequencer.saveToXml(*xml);
	copyXmlToBinary(*xml, destData);
}

void GrmMonolithAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
	std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
	if (xmlState && xmlState->hasTagName(apvts.state.getType()))
	{
		apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
		midiLearn.loadFromXml(*xmlState);
		sequencer.loadFromXml(*xmlState);
	}
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	return new GrmMonolithAudioProcessor();
}