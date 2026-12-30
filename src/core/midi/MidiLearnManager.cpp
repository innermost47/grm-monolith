// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiLearnManager.h"
#include <algorithm>
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr int NOTE_BASE = 128; // Keep legacy CC numbers, followed by packed note links.
		constexpr bool isNote(int link) { return link >= NOTE_BASE; }
	}

	MidiLearnManager::MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes)
		: pads(routes), mappings(ParameterRegistry::definitions().size())
	{
		for (auto &cc : mappings)
			cc.store(-1);

		parameters.reserve(mappings.size());
		for (const auto &def : ParameterRegistry::definitions())
			parameters.push_back(apvts.getParameter(def.id));
	}

	bool MidiLearnManager::isLearned(int cc) const
	{
		return std::any_of(std::begin(mappings), std::end(mappings), [cc](const auto &mapped) { return mapped.load() == cc; });
	}

	int MidiLearnManager::mapping(int paramIndex) const
	{
		return isValidIndex(paramIndex) ? mappings[paramIndex].load() : -1;
	}

	void MidiLearnManager::setMapping(int paramIndex, int link)
	{
		if (!isValidIndex(paramIndex))
			return;
		const int before = mappings[paramIndex].exchange(link);
		if (isNote(before) != isNote(link))
			noteMappings.fetch_add(isNote(link) ? 1 : -1);
	}

	juce::String MidiLearnManager::label(int link, bool detailed) const
	{
		if (isNote(link))
			return pads.describe(link - NOTE_BASE, detailed);
		return link >= 0 ? "CC " + juce::String(link) : juce::String();
	}

	int MidiLearnManager::getMappedCC(int paramIndex) const
	{
		const int link = mapping(paramIndex);
		return isNote(link) ? -1 : link;
	}

	void MidiLearnManager::setMappedCC(int paramIndex, int cc)
	{
		setMapping(paramIndex, cc >= 0 && cc < NOTE_BASE ? cc : -1);
	}

	void MidiLearnManager::clearMapping(int paramIndex)
	{
		setMappedCC(paramIndex, -1);
	}

	void MidiLearnManager::clearAll()
	{
		for (int i = 0; i < count(); ++i)
			clearMapping(i);
		cancelLearn();
		pads.clear();
	}

	bool MidiLearnManager::take(int source, const juce::MidiMessage &msg, midibutton::Presses &presses)
	{
		const bool learning = isValidIndex(learningParamIndex.load()) && (msg.isController() || msg.isNoteOn());
		const bool button = pads.take(source, msg, presses, learning);
		// Ordinary CCs still reach parameters at their sample position in the controller path.
		if (!button && !msg.isNoteOnOrOff())
			return false;
		const bool mapped = processMidiMessage(msg, source);
		return button || mapped;
	}

	bool MidiLearnManager::processMidiMessage(const juce::MidiMessage &msg, int source)
	{
		const bool control = msg.isController();
		if (!control && (!msg.isNoteOnOrOff() || source == MidiRoutes::WINDOW))
			return false;

		const int heard = control ? msg.getControllerNumber() : MidiButtons::packed(source, msg);
		if (control || msg.isNoteOn())
			if (const int wanted = learningParamIndex.exchange(-1); isValidIndex(wanted))
				setMapping(wanted, control ? heard : NOTE_BASE + heard);

		if (!control && noteMappings.load() == 0)
			return false;
		const float value = control ? msg.getControllerValue() / static_cast<float>(NOTE_BASE - 1) : msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f;
		bool matched = false;
		for (size_t i = 0; i < parameters.size(); ++i)
		{
			const int link = mappings[i].load();
			if (control ? link != heard : !isNote(link) || !pads.same(link - NOTE_BASE, heard))
				continue;
			if (parameters[i] != nullptr)
				parameters[i]->setValueNotifyingHost(value);
			matched = true;
		}
		return matched;
	}

	std::unique_ptr<juce::XmlElement> MidiLearnManager::toXml() const
	{
		auto learnXml = std::make_unique<juce::XmlElement>("MIDI_LEARN");
		const auto &defs = ParameterRegistry::definitions();
		for (size_t i = 0; i < defs.size(); ++i)
		{
			const int link = mappings[i].load();
			if (link >= 0)
			{
				auto *mapXml = learnXml->createNewChildElement("MAP");
				mapXml->setAttribute("id", defs[i].id);
				if (isNote(link))
					pads.writeLink(*mapXml, link - NOTE_BASE);
				else
					mapXml->setAttribute("cc", link);
			}
		}
		pads.write(*learnXml);
		return learnXml;
	}

	void MidiLearnManager::fromXml(const juce::XmlElement &learnXml)
	{
		clearAll();
		pads.read(learnXml);
		const auto &defs = ParameterRegistry::definitions();
		for (auto *mapXml : learnXml.getChildIterator())
		{
			if (!mapXml->hasTagName("MAP"))
				continue;

			juce::String id = mapXml->getStringAttribute("id");
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].id == id)
				{
					const int index = static_cast<int>(i);
					if (mapXml->hasAttribute("cc"))
						setMappedCC(index, mapXml->getIntAttribute("cc", -1));
					else if (const int note = pads.readLink(*mapXml); note >= 0)
						setMapping(index, NOTE_BASE + note);
					break;
				}
			}
		}
	}
}
