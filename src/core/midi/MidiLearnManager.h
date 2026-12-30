// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/midi/MidiButtons.h"

namespace instrument
{
	// One input per destination. A stroke can move many parameters and press many buttons.
	// Parameter pointers are resolved once at construction: no string lookup or allocation per message.
	class MidiLearnManager
	{
	public:
		MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes);

		void startLearn(int paramIndex) { pads.cancel(); learningParamIndex.store(paramIndex); }
		void learnButton(int button, bool trigger) { learningParamIndex.store(-1); pads.learn(button, trigger); }
		void learnButton(int button) { learnButton(button, pads.triggers(button)); }
		MidiButtons &buttons() { return pads; }
		const MidiButtons &buttons() const { return pads; }
		void cancelLearn() { learningParamIndex.store(-1); }
		bool isLearning(int paramIndex) const { return learningParamIndex.load() == paramIndex; }
		int getLearningParamIndex() const { return learningParamIndex.load(); }

		bool isLearned(int cc) const; // by any parameter
		int count() const { return static_cast<int>(parameters.size()); } // every parameter of the registry
		int mapping(int paramIndex) const;
		void setMapping(int paramIndex, int link);
		juce::String label(int link, bool detailed = false) const;
		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc);
		void clearMapping(int paramIndex);
		void clearAll(); // the buttons too

		bool processMidiMessage(const juce::MidiMessage &msg, int source = MidiRoutes::HOST);
		// Before anything else hears a message: whether it is for a button, and what it did to it.
		bool take(int source, const juce::MidiMessage &msg, midibutton::Presses &presses);

		std::unique_ptr<juce::XmlElement> toXml() const;
		void fromXml(const juce::XmlElement &midiLearnElement);

	private:
		bool isValidIndex(int paramIndex) const { return paramIndex >= 0 && paramIndex < count(); }

		MidiButtons pads;
		std::atomic<int> learningParamIndex{-1};
		std::atomic<int> noteMappings{0};
		std::vector<std::atomic<int>> mappings;
		std::vector<juce::RangedAudioParameter *> parameters;
	};
}
