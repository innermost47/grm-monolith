// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/midi/MidiLearnManager.h"
#include <algorithm>
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr int NOTE_BASE = 128; // Under it, the number of a CC of any channel and any device; from it on, what MidiButtons packs.
		constexpr bool isPacked(int link) { return link >= NOTE_BASE; }
	}

	MidiLearnManager::MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes)
		: pads(routes)
	{
		parameters.reserve(ParameterRegistry::definitions().size());
		for (const auto &def : ParameterRegistry::definitions())
			parameters.push_back(apvts.getParameter(def.id));
	}

	bool MidiLearnManager::matches(int link, int heard) const
	{
		return isPacked(link) ? pads.same(link - NOTE_BASE, heard) : link >= 0 && MidiButtons::isControl(heard) && MidiButtons::numberOf(heard) == link;
	}

	bool MidiLearnManager::isLearned(const juce::MidiMessage &controller, int source) const
	{
		const int heard = MidiButtons::packed(source, controller);
		for (int i = 0; i < MidiLinks::ROOM; ++i)
			if (matches(links.at(i).control, heard))
				return true;
		return false;
	}

	int MidiLearnManager::linkedCount() const
	{
		int linked = 0;
		for (int i = 0; i < count(); ++i)
			linked += mapping(i) >= 0;
		return linked;
	}

	juce::String MidiLearnManager::label(int link, bool detailed) const
	{
		if (isPacked(link))
			return pads.describe(link - NOTE_BASE, detailed);
		return link >= 0 ? "CC " + juce::String(link) : juce::String();
	}

	int MidiLearnManager::getMappedCC(int paramIndex) const
	{
		for (const int link : mappingsOf(paramIndex))
			if (!isPacked(link) || MidiButtons::isControl(link - NOTE_BASE))
				return isPacked(link) ? MidiButtons::numberOf(link - NOTE_BASE) : link;
		return -1;
	}

	void MidiLearnManager::setMappedCC(int paramIndex, int cc)
	{
		clearMapping(paramIndex);
		if (isValidIndex(paramIndex) && cc < NOTE_BASE)
			links.add({paramIndex, cc});
	}

	void MidiLearnManager::clearAll()
	{
		links.clear();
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

		const int heard = MidiButtons::packed(source, msg);
		if (control || msg.isNoteOn())
			if (const int wanted = learningParamIndex.exchange(-1); isValidIndex(wanted))
			{
				bool already = false;
				for (int i = 0; i < MidiLinks::ROOM && !already; ++i)
					already = links.at(i).target == wanted && matches(links.at(i).control, heard);
				if (!already)
					links.add({wanted, NOTE_BASE + heard});
			}

		const float value = control ? msg.getControllerValue() / static_cast<float>(NOTE_BASE - 1) : msg.isNoteOn() ? msg.getFloatVelocity() : 0.0f;
		bool matched = false;
		for (int i = 0; i < MidiLinks::ROOM; ++i)
		{
			const auto link = links.at(i);
			if (!matches(link.control, heard) || !isValidIndex(link.target))
				continue;
			if (auto *parameter = parameters[static_cast<std::size_t>(link.target)])
				parameter->setValueNotifyingHost(value);
			matched = true;
		}
		return matched;
	}

	std::unique_ptr<juce::XmlElement> MidiLearnManager::toXml() const
	{
		auto learnXml = std::make_unique<juce::XmlElement>("MIDI_LEARN");
		const auto &defs = ParameterRegistry::definitions();
		for (const auto &link : links.all())
		{
			auto *mapXml = learnXml->createNewChildElement("MAP");
			mapXml->setAttribute("id", defs[static_cast<std::size_t>(link.target)].id);
			if (isPacked(link.control))
				pads.writeLink(*mapXml, link.control - NOTE_BASE);
			else
				mapXml->setAttribute("cc", link.control);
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
					if (mapXml->hasAttribute("cc") && !mapXml->hasAttribute("channel")) // of an older session
						links.add({index, juce::jlimit(-1, NOTE_BASE - 1, mapXml->getIntAttribute("cc", -1))});
					else if (const int packed = pads.readLink(*mapXml); packed >= 0)
						links.add({index, NOTE_BASE + packed});
					break;
				}
			}
		}
	}
}
