// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/MidiLearnManager.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr float MIDI_CC_MAX_VALUE = 127.0f;
	}

	MidiLearnManager::MidiLearnManager()
	{
		for (auto &cc : paramToCC)
			cc.store(-1);
	}

	int MidiLearnManager::getMappedCC(int paramIndex) const
	{
		return isValidIndex(paramIndex) ? paramToCC[paramIndex].load() : -1;
	}

	void MidiLearnManager::setMappedCC(int paramIndex, int cc)
	{
		if (isValidIndex(paramIndex))
			paramToCC[paramIndex].store(cc);
	}

	void MidiLearnManager::clearMapping(int paramIndex)
	{
		setMappedCC(paramIndex, -1);
	}

	void MidiLearnManager::clearAll()
	{
		for (auto &cc : paramToCC)
			cc.store(-1);
		learningParamIndex.store(-1);
	}

	void MidiLearnManager::processMidiMessage(const juce::MidiMessage &msg, juce::AudioProcessorValueTreeState &apvts)
	{
		if (!msg.isController())
			return;

		const int cc = msg.getControllerNumber();
		const float normVal = msg.getControllerValue() / MIDI_CC_MAX_VALUE;

		int learnIdx = learningParamIndex.load();
		if (isValidIndex(learnIdx))
		{
			for (auto &mapped : paramToCC)
			{
				if (mapped.load() == cc)
					mapped.store(-1);
			}

			paramToCC[learnIdx].store(cc);
			learningParamIndex.store(-1);
		}

		const auto &defs = ParameterRegistry::definitions();
		for (size_t i = 0; i < defs.size() && i < MAX_PARAMS; ++i)
		{
			if (paramToCC[i].load() == cc)
			{
				if (auto *param = apvts.getParameter(defs[i].id))
					param->setValueNotifyingHost(normVal);
			}
		}
	}

	void MidiLearnManager::saveToXml(juce::XmlElement &xml) const
	{
		auto *learnXml = xml.createNewChildElement("MIDI_LEARN");
		const auto &defs = ParameterRegistry::definitions();
		for (size_t i = 0; i < defs.size() && i < MAX_PARAMS; ++i)
		{
			int cc = paramToCC[i].load();
			if (cc >= 0)
			{
				auto *mapXml = learnXml->createNewChildElement("MAP");
				mapXml->setAttribute("id", defs[i].id);
				mapXml->setAttribute("cc", cc);
			}
		}
	}

	void MidiLearnManager::loadFromXml(const juce::XmlElement &xml)
	{
		clearAll();
		auto *learnXml = xml.getChildByName("MIDI_LEARN");
		if (learnXml == nullptr)
			return;

		const auto &defs = ParameterRegistry::definitions();
		for (auto *mapXml : learnXml->getChildIterator())
		{
			if (!mapXml->hasTagName("MAP"))
				continue;

			juce::String id = mapXml->getStringAttribute("id");
			int cc = mapXml->getIntAttribute("cc", -1);
			for (size_t i = 0; i < defs.size(); ++i)
			{
				if (defs[i].id == id)
				{
					setMappedCC(static_cast<int>(i), cc);
					break;
				}
			}
		}
	}
}
