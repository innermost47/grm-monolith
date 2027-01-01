// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <atomic>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include "core/midi/MidiButtons.h"
#include "models/midi/MappingLink.hpp"

namespace instrument
{
	// A parameter may have several controls, on one device or on several: the last one that moves has it. A stroke can move many parameters and press many buttons.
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

		bool isLearned(const juce::MidiMessage &controller, int source) const; // by any parameter
		int count() const { return static_cast<int>(parameters.size()); } // every parameter of the registry
		int linkedCount() const; // those that have a control
		int mapping(int paramIndex) const { return links.firstOf(paramIndex); } // the first of its controls, or -1
		int mappingCount(int paramIndex) const { return links.countOf(paramIndex); }
		std::vector<int> mappingsOf(int paramIndex) const { return links.controlsOf(paramIndex); }
		std::vector<MidiLink> mappings() const { return links.all(); }
		std::vector<MappingLink> table() const; // the buttons too, one control after the other
		void setMappings(const std::vector<MidiLink> &wanted) { links.set(wanted); }
		juce::String label(int link, bool detailed = false) const;
		static int controlOf(int packed); // and back
		static int packedOf(int link); // as MidiButtons has them, or -1 for a CC of an older session, which comes from anywhere
		void learn(const MappingTarget &target);
		bool isLearning(const MappingTarget &target) const;
		bool isLearning() const { return learningParamIndex.load() >= 0 || pads.learned() >= 0; }
		void forget(const MappingTarget &target, int control);
		void setRange(const MappingLink &link); // of a parameter
		void rebind(int from, int to); // the second one does all that the first one did
		// The last control that was moved, or the last key that was struck, on a controller, and how many times one was. -1 for none yet.
		struct Heard { int control = -1; unsigned times = 0; };
		Heard heard() const;
		bool matches(int link, int heard) const; // a control as it was learned, and what was just heard, packed
		unsigned touches() const { return touched.load(std::memory_order_relaxed); } // moves each time a control that is linked does
		int getMappedCC(int paramIndex) const;
		void setMappedCC(int paramIndex, int cc); // the only one it has then, on any channel of any device
		void clearMapping(int paramIndex) { links.forget(paramIndex); }
		void clearMapping(int paramIndex, int link) { links.remove({paramIndex, link}); }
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
		std::atomic<unsigned> touched{0};
		std::atomic<std::uint64_t> last{0}; // the times over the control
		MidiLinks links; // a CC alone, as older sessions have it, or NOTE_BASE over what MidiButtons packs
		std::vector<juce::RangedAudioParameter *> parameters;
	};
}
