// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <array>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>

namespace instrument
{
	// Lock-free CC -> parameter mapping, driven from the audio thread.
	class MidiLearnManager
	{
	public:
		static constexpr int MAX_PARAMS = 128;

		MidiLearnManager();

		void startLearn(int paramIndex) { learningParamIndex.store(paramIndex); }
		void cancelLearn() { learningParamIndex.store(-1); }
		bool isLearning(int paramIndex) const { return learningParamIndex.load() == paramIndex; }
		int getLearningParamIndex() const { return learningParamIndex.load(); }

		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc);
		void clearMapping(int paramIndex);
		void clearAll();

		void processMidiMessage(const juce::MidiMessage &msg, juce::AudioProcessorValueTreeState &apvts);

		void saveToXml(juce::XmlElement &xml) const;
		void loadFromXml(const juce::XmlElement &xml);

	private:
		static bool isValidIndex(int paramIndex) { return paramIndex >= 0 && paramIndex < MAX_PARAMS; }

		std::atomic<int> learningParamIndex{-1};
		std::array<std::atomic<int>, MAX_PARAMS> paramToCC;
	};
}
