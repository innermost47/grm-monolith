// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/MidiButtons.h"

namespace instrument
{
	// What each controller moves: a parameter (CC), or a button of the window (MidiButtons). Lock-free, driven from the audio thread. A
	// controller does one thing: learned again, it leaves what it did.
	// Parameter pointers are resolved once at construction: no string lookup or allocation per message.
	class MidiLearnManager
	{
	public:
		MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes);

		void startLearn(int paramIndex) { pads.cancel(); learningParamIndex.store(paramIndex); }
		void learnButton(int button) { learningParamIndex.store(-1); pads.learn(button); }
		MidiButtons &buttons() { return pads; }
		const MidiButtons &buttons() const { return pads; }
		void cancelLearn() { learningParamIndex.store(-1); }
		bool isLearning(int paramIndex) const { return learningParamIndex.load() == paramIndex; }
		int getLearningParamIndex() const { return learningParamIndex.load(); }

		bool isLearned(int cc) const; // by any parameter
		int count() const { return static_cast<int>(parameters.size()); } // every parameter of the registry
		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc);
		void clearMapping(int paramIndex);
		void clearAll(); // the buttons too

		void processMidiMessage(const juce::MidiMessage &msg);
		// Before anything else hears a message: whether it is for a button, and what it did to it.
		bool pressButton(int source, const juce::MidiMessage &msg, midibutton::Press &press);

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &midiLearnElement);

	private:
		bool isValidIndex(int paramIndex) const { return paramIndex >= 0 && paramIndex < count(); }

		MidiButtons pads;
		std::atomic<int> learningParamIndex{-1};
		std::vector<std::atomic<int>> paramToCC;
		std::vector<juce::RangedAudioParameter *> parameters;
	};
}
