// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/MidiLearnManager.h"
#include <algorithm>
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr float MIDI_CC_MAX_VALUE = 127.0f;
	}

	MidiLearnManager::MidiLearnManager(juce::AudioProcessorValueTreeState &apvts, MidiRoutes &routes)
		: pads(routes), paramToCC(ParameterRegistry::definitions().size())
	{
		for (auto &cc : paramToCC)
			cc.store(-1);

		parameters.reserve(paramToCC.size());
		for (const auto &def : ParameterRegistry::definitions())
			parameters.push_back(apvts.getParameter(def.id));
	}

	bool MidiLearnManager::isLearned(int cc) const
	{
		return std::any_of(std::begin(paramToCC), std::end(paramToCC), [cc](const auto &mapped) { return mapped.load() == cc; });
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
		pads.clear();
	}

	bool MidiLearnManager::pressButton(int source, const juce::MidiMessage &msg, midibutton::Press &press)
	{
		if (msg.isController() && isValidIndex(learningParamIndex.load()))
		{
			pads.release(source, msg);
			return false;
		}
		const bool taken = pads.take(source, msg, press);
		if (press.learned && msg.isController())
			for (auto &mapped : paramToCC)
				if (mapped.load() == msg.getControllerNumber())
					mapped.store(-1);
		return taken;
	}

	void MidiLearnManager::processMidiMessage(const juce::MidiMessage &msg)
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

		for (size_t i = 0; i < parameters.size(); ++i)
		{
			if (paramToCC[i].load() == cc && parameters[i] != nullptr)
				parameters[i]->setValueNotifyingHost(normVal);
		}
	}

	std::unique_ptr<juce::XmlElement> MidiLearnManager::toXml() const
	{
		auto learnXml = std::make_unique<juce::XmlElement>("MIDI_LEARN");
		const auto &defs = ParameterRegistry::definitions();
		for (size_t i = 0; i < defs.size(); ++i)
		{
			int cc = paramToCC[i].load();
			if (cc >= 0)
			{
				auto *mapXml = learnXml->createNewChildElement("MAP");
				mapXml->setAttribute("id", defs[i].id);
				mapXml->setAttribute("cc", cc);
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
