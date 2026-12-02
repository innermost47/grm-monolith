// SPDX - License - Identifier : AGPL - 3.0 - or -later
// Copyright(C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "core/NetworkSolver.h"
#include "core/ParameterRegistry.h"
#include "core/SessionState.h"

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
			juce::NormalisableRange<float> range(def.min, def.max);
			if (def.logScale)
				range.setSkewForCentre(std::sqrt(def.min * def.max));

			params.push_back(std::make_unique<juce::AudioParameterFloat>(
				juce::ParameterID(def.id, 1),
				def.name,
				range,
				def.defaultValue,
				juce::AudioParameterFloatAttributes().withLabel(def.unit)));
		}
	}
	return { params.begin(), params.end() };
}

GrmMonolithAudioProcessor::GrmMonolithAudioProcessor()
	: AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
	apvts(*this, nullptr, "PARAMS", createLayout()),
	parameterSource(apvts),
	midiLearn(apvts),
	presets(apvts)
{
	solver = std::make_unique<instrument::SolverThread>(parameterSource, modelExchange);
}

GrmMonolithAudioProcessor::~GrmMonolithAudioProcessor()
{
	solver.reset();
}

void GrmMonolithAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
	solver->setSampleRate(sampleRate);
	engine.prepare(sampleRate, samplesPerBlock);

	instrument::Model initialModel;
	if (instrument::NetworkSolver::solve(instrument::ParameterRegistry::snapshot(parameterSource), sampleRate, initialModel))
		engine.updateModel(initialModel);
}

void GrmMonolithAudioProcessor::releaseResources() {}

void GrmMonolithAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
	juce::ScopedNoDenormals noDenormals;

	if (const auto* newModel = modelExchange.consume())
		engine.updateModel(*newModel);

	const int numSamples = buffer.getNumSamples();
	const auto transport = readTransport(numSamples);
	const int stepCount = sequencerPlayer.schedule(transport, getSampleRate(), numSamples);
	if (!transport.playing)
	{
		sequencer.currentStep.store(-1);
		sequencerPlayer.releaseAll(engine);
	}

	// The block is rendered in ranges split at every MIDI event and step boundary: sample accurate.
	buffer.clear();
	engine.beginBlock();
	int cursor = 0;
	int nextStep = 0;

	auto renderUntil = [&](int position)
	{
		if (position > cursor)
		{
			engine.renderRange(buffer, cursor, position - cursor);
			cursor = position;
		}
	};
	auto playStepsUntil = [&](int position)
	{
		while (nextStep < stepCount && sequencerPlayer.event(nextStep).sampleOffset <= position)
		{
			const auto& e = sequencerPlayer.event(nextStep++);
			renderUntil(e.sampleOffset);
			sequencerPlayer.playStep(sequencer, engine, e.step);
		}
	};

	for (const auto metadata : midiMessages)
	{
		const int position = juce::jlimit(0, numSamples - 1, metadata.samplePosition);
		playStepsUntil(position);
		renderUntil(position);

		const auto msg = metadata.getMessage();
		midiLearn.processMidiMessage(msg);
		if (msg.isNoteOn())
			engine.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
		else if (msg.isNoteOff())
			engine.noteOff(msg.getNoteNumber());
	}

	playStepsUntil(numSamples - 1);
	renderUntil(numSamples);
	engine.endBlock();
}

bool GrmMonolithAudioProcessor::isHostDriven() const
{
	return wrapperType != wrapperType_Standalone;
}

instrument::TransportState GrmMonolithAudioProcessor::readTransport(int numSamples)
{
	if (!isHostDriven())
		return internalClock.advance(sequencer.isPlaying.load(), sequencer.bpm.load(), getSampleRate(), numSamples);

	// Inside a host the host's transport is the only master of the sequencer.
	instrument::TransportState state;
	state.bpm = sequencer.bpm.load();
	if (auto* playHead = getPlayHead())
	{
		if (const auto position = playHead->getPosition())
		{
			if (const auto bpm = position->getBpm())
			{
				state.bpm = *bpm;
				sequencer.bpm.store(static_cast<float>(*bpm));
			}
			if (const auto ppq = position->getPpqPosition())
			{
				state.ppq = *ppq;
				state.playing = position->getIsPlaying();
			}
		}
	}
	return state;
}

juce::AudioProcessorEditor* GrmMonolithAudioProcessor::createEditor()
{
	return new GrmMonolithPluginEditor(*this);
}

void GrmMonolithAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
	const auto parameters = apvts.copyState().createXml();
	const auto xml = instrument::SessionState::compose(*parameters, *sequencer.toXml(), *midiLearn.toXml());
	copyXmlToBinary(*xml, destData);
}

void GrmMonolithAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
	const std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
	if (xmlState == nullptr)
		return;

	const auto parts = instrument::SessionState::decompose(*xmlState, apvts.state.getType().toString());
	if (parts.parameters)
		apvts.replaceState(juce::ValueTree::fromXml(*parts.parameters));
	if (parts.sequencer)
		sequencer.fromXml(*parts.sequencer);
	if (parts.midiLearn)
		midiLearn.fromXml(*parts.midiLearn);
	else
		midiLearn.clearAll();
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
	return new GrmMonolithAudioProcessor();
}