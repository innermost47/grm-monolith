// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PluginProcessor.h"
#include <cmath>
#include <cstdio>

namespace
{
	class HostClock final : public juce::AudioPlayHead
	{
	public:
		PositionInfo position;
		juce::Optional<PositionInfo> getPosition() const override { return position; }
	};

	bool checkLoop(int blockSize, double rate, int late, bool split)
	{
		using namespace instrument;
		constexpr double bpm = 126.0;
		constexpr int bars = 5;
		const double samplesPerStep = rate * SECONDS_PER_MINUTE * SEQ_STEP_IN_QUARTERS / bpm;
		const auto grid = [=](int step) { return static_cast<int>(std::lround(step * samplesPerStep)); };
		HostClock host;
		host.position.setBpm(bpm);
		host.position.setIsPlaying(true);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("pattern-timing"));
		processor->setPlayHead(&host);
		processor->setRateAndBufferSizeDetails(rate, blockSize);
		processor->prepareToPlay(rate, blockSize);
		processor->getAPVTS().getParameter(SEQ_MIDI_MODE_ID)->setValueNotifyingHost(1.0f);
		auto &data = processor->getSequencerData();
		data.liveMode.store(false);
		juce::AudioBuffer<float> audio(2, blockSize);
		juce::MidiBuffer midi;
		int nextBar = 0, expected = 0;
		for (int start = 0; start < grid(bars * SEQ_STEPS);)
		{
			int end = start + blockSize;
			const int boundary = grid(nextBar * SEQ_STEPS);
			const int attack = boundary + (nextBar % 2 ? late : 0);
			if (split && attack > boundary && start < attack && end > attack)
				end = attack;
			host.position.setPpqPosition(start * bpm / (rate * SECONDS_PER_MINUTE));
			audio.setSize(2, end - start, false, false, true);
			midi.clear();
			if (attack < end)
			{
				if (nextBar > 0)
					midi.addEvent(juce::MidiMessage::noteOff(1, SEQ_PATTERN_KEY_FIRST), attack - start);
				midi.addEvent(juce::MidiMessage::noteOn(1, SEQ_PATTERN_KEY_FIRST, 1.0f), attack - start);
				++nextBar;
			}
			processor->processBlock(audio, midi);
			if (end > grid(expected) + 1)
			{
				if (data.currentStep.load() != expected % SEQ_STEPS)
				{
					std::printf("step %d expected %d got %d\n", expected, expected % SEQ_STEPS, data.currentStep.load());
					return false;
				}
				++expected;
			}
			start = end;
		}
		return expected >= bars * SEQ_STEPS;
	}
}

int main()
{
	juce::ScopedJuceInitialiser_GUI runtime;
	juce::AudioProcessor::setTypeOfNextNewPlugin(juce::AudioProcessor::wrapperType_VST3);
	bool ok = true;
	for (int block : {64, 257, 512})
		for (int offset : {-1, 0, 1})
		{
			const bool passed = checkLoop(block, block == 257 ? 44100.0 : 48000.0, offset, block == 512);
			std::printf("[%s] 126 BPM, block %d, alternating MIDI offset %+d\n", passed ? "PASS" : "FAIL", block, offset);
			ok &= passed;
		}
	return ok ? 0 : 1;
}
