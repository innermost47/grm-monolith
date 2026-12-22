// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>

namespace instrument
{
	// Lock-free CC -> parameter mapping, driven from the audio thread.
	// Parameter pointers are resolved once at construction: no string lookup or allocation per message.
	class MidiLearnManager
	{
	public:
		explicit MidiLearnManager(juce::AudioProcessorValueTreeState &apvts);

		void startLearn(int paramIndex) { learningParamIndex.store(paramIndex); }
		void cancelLearn() { learningParamIndex.store(-1); }
		bool isLearning(int paramIndex) const { return learningParamIndex.load() == paramIndex; }
		int getLearningParamIndex() const { return learningParamIndex.load(); }

		bool isLearned(int cc) const; // by any parameter
		int count() const { return static_cast<int>(parameters.size()); } // every parameter of the registry
		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc);
		void clearMapping(int paramIndex);
		void clearAll();

		void processMidiMessage(const juce::MidiMessage &msg);

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &midiLearnElement);

	private:
		bool isValidIndex(int paramIndex) const { return paramIndex >= 0 && paramIndex < count(); }

		std::atomic<int> learningParamIndex{-1};
		std::vector<std::atomic<int>> paramToCC;
		std::vector<juce::RangedAudioParameter *> parameters;
	};
}
