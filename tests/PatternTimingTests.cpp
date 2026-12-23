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

	bool checkTransition(bool standalone, int beats)
	{
		using namespace instrument;
		juce::AudioProcessor::setTypeOfNextNewPlugin(standalone ? juce::AudioProcessor::wrapperType_Standalone : juce::AudioProcessor::wrapperType_VST3);
		HostClock host;
		host.position.setBpm(120);
		host.position.setIsPlaying(true);
		host.position.setTimeSignature(juce::AudioPlayHead::TimeSignature{6, 8});
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("pattern-grid"));
		processor->setPlayHead(&host);
		constexpr int block = 257;
		processor->setRateAndBufferSizeDetails(48000, block);
		processor->prepareToPlay(48000, block);
		auto &data = processor->getSequencerData();
		data.setTiming({120.f, static_cast<std::int16_t>(standalone ? 608 : 0), false});
		data.selectPattern(1);
		data.setTiming({60.f, static_cast<std::int16_t>(SequencerGrid::signature(beats, 4)), true});
		data.selectPattern(0);
		data.liveMode.store(true);
		data.isPlaying.store(true);
		juce::AudioBuffer<float> audio(2, block);
		juce::MidiBuffer midi;
		const int interval = standalone ? 16000 : 8000;
		for (int start = 0; start < 72000 + (beats * 3 + 1) * interval; start += block)
		{
			if (start == block)
			{
				data.livePendingPattern.store(1);
				data.tracks[0].requested.store(false);
			}
			host.position.setPpqPosition(start / 24000.0);
			host.position.setPpqPositionOfLastBarStart(3.0 * (start / 72000));
			processor->processBlock(audio, midi);
			const int sample = start + block - 1;
			const bool changed = sample >= 72000;
			const int expected = changed ? ((sample - 72000) / interval) % (beats * 3) : sample / 6000;
			if (data.currentStep.load() != expected || data.playingPattern.load() != int(changed) || data.tracks[0].running.load() == changed)
			{
				std::printf("sample %d expected step %d got %d, pattern %d\n", sample, expected, data.currentStep.load(), data.playingPattern.load());
				return false;
			}
		}
		return true;
	}

	// A pattern with a track of three bars, then one with a track of two launched on the second bar of it: which step plays at each moment.
	bool checkBars(bool standalone)
	{
		using namespace instrument;
		juce::AudioProcessor::setTypeOfNextNewPlugin(standalone ? juce::AudioProcessor::wrapperType_Standalone : juce::AudioProcessor::wrapperType_VST3);
		constexpr int block = 257, bar = 96000, step = bar / SEQ_STEPS;
		HostClock host;
		host.position.setBpm(120);
		host.position.setIsPlaying(true);
		auto processor = std::make_unique<GrmMonolithAudioProcessor>(juce::File::createTempFile("pattern-bars"));
		processor->setPlayHead(&host);
		processor->setRateAndBufferSizeDetails(48000, block);
		processor->prepareToPlay(48000, block);
		auto &data = processor->getSequencerData();
		data.patterns[0].bars[1].store(3);
		data.patterns[1].bars[2].store(2);
		data.selectPattern(0);
		data.liveMode.store(true);
		data.isPlaying.store(true);
		juce::AudioBuffer<float> audio(2, block);
		juce::MidiBuffer midi;
		const int from = standalone ? 0 : 4; // the bar the host starts at: the second of the pattern
		constexpr int CHANGE = 5;
		for (int start = 0; start < 9 * bar; start += block)
		{
			if (start / bar == CHANGE - 1 && start % bar > bar / 2 && start % bar <= bar / 2 + block)
				data.livePendingPattern.store(1);
			host.position.setPpqPosition(from * 4.0 + start / 24000.0);
			host.position.setPpqPositionOfLastBarStart(4.0 * (from + start / bar));
			processor->processBlock(audio, midi);
			const int sample = start + block - 1, at = sample / bar, inBar = sample % bar / step;
			const int expected = (at < CHANGE ? (from + at) % 3 : (at - CHANGE) % 2) * SEQ_STEPS + inBar;
			if (data.currentStep.load() != expected || data.playingPattern.load() != int(at >= CHANGE))
			{
				std::printf("bar %d expected step %d got %d, pattern %d\n", at, expected, data.currentStep.load(), data.playingPattern.load());
				return false;
			}
		}
		return true;
	}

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
	for (bool standalone : {false, true})
		for (int beats : {3, 5})
		{
			const bool passed = checkTransition(standalone, beats);
			std::printf("[%s] %s 6/8 to %d/4 triplets and simultaneous track stop\n", passed ? "PASS" : "FAIL", standalone ? "Standalone" : "DAW", beats);
			ok &= passed;
		}
	for (bool standalone : {false, true})
	{
		const bool passed = checkBars(standalone);
		std::printf("[%s] %s three bars, then two launched within them\n", passed ? "PASS" : "FAIL", standalone ? "Standalone" : "DAW");
		ok &= passed;
	}
	return ok ? 0 : 1;
}
