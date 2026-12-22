// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace instrument
{
	// Lock-free CC -> parameter mapping, driven from the audio thread.
	// Parameter pointers are resolved once at construction: no string lookup or allocation per message.
	class MidiLearnManager
	{
	public:
		static constexpr int MAX_PARAMS = 512; // Includes all eight LFO slots per module.

		explicit MidiLearnManager(juce::AudioProcessorValueTreeState &apvts);

		void startLearn(int paramIndex) { learningParamIndex.store(paramIndex); }
		void cancelLearn() { learningParamIndex.store(-1); }
		bool isLearning(int paramIndex) const { return learningParamIndex.load() == paramIndex; }
		int getLearningParamIndex() const { return learningParamIndex.load(); }

		bool isLearned(int cc) const; // by any parameter
		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc);
		void clearMapping(int paramIndex);
		void clearAll();

		void processMidiMessage(const juce::MidiMessage &msg);

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &midiLearnElement);

	private:
		static bool isValidIndex(int paramIndex) { return paramIndex >= 0 && paramIndex < MAX_PARAMS; }

		std::atomic<int> learningParamIndex{-1};
		std::array<std::atomic<int>, MAX_PARAMS> paramToCC;
		std::array<juce::RangedAudioParameter *, MAX_PARAMS> parameters{};
		int parameterCount = 0;
	};
}
