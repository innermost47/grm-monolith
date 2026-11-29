// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include "models/parameters.hpp"

class MidiLearnManager
{
public:
	static constexpr int MAX_PARAMS = 128;

	MidiLearnManager()
	{
		for (int i = 0; i < MAX_PARAMS; ++i)
			paramToCC[i].store(-1);
	}

	void startLearn(int paramIndex)
	{
		learningParamIndex.store(paramIndex);
	}

	void cancelLearn()
	{
		learningParamIndex.store(-1);
	}

	bool isLearning(int paramIndex) const
	{
		return learningParamIndex.load() == paramIndex;
	}

	int getLearningParamIndex() const
	{
		return learningParamIndex.load();
	}

	int getMappedCC(int paramIndex) const
	{
		if (paramIndex >= 0 && paramIndex < MAX_PARAMS)
			return paramToCC[paramIndex].load();
		return -1;
	}

	void setMappedCC(int paramIndex, int cc)
	{
		if (paramIndex >= 0 && paramIndex < MAX_PARAMS)
			paramToCC[paramIndex].store(cc);
	}

	void clearMapping(int paramIndex)
	{
		if (paramIndex >= 0 && paramIndex < MAX_PARAMS)
			paramToCC[paramIndex].store(-1);
	}

	void clearAll()
	{
		for (int i = 0; i < MAX_PARAMS; ++i)
			paramToCC[i].store(-1);
		learningParamIndex.store(-1);
	}

	void processMidiMessage(const juce::MidiMessage& msg, juce::AudioProcessorValueTreeState& apvts)
	{
		if (!msg.isController())
			return;

		const int cc = msg.getControllerNumber();
		const float normVal = msg.getControllerValue() / 127.0f;

		int learnIdx = learningParamIndex.load();
		if (learnIdx >= 0 && learnIdx < MAX_PARAMS)
		{
			for (int i = 0; i < MAX_PARAMS; ++i)
			{
				if (paramToCC[i].load() == cc)
					paramToCC[i].store(-1);
			}

			paramToCC[learnIdx].store(cc);
			learningParamIndex.store(-1);
		}

		const auto& defs = instrument::get_model_parameters();
		for (size_t i = 0; i < defs.size() && i < MAX_PARAMS; ++i)
		{
			if (paramToCC[i].load() == cc)
			{
				if (auto* param = apvts.getParameter(defs[i].id))
					param->setValueNotifyingHost(normVal);
			}
		}
	}

	void saveToXml(juce::XmlElement& xml) const
	{
		auto* learnXml = xml.createNewChildElement("MIDI_LEARN");
		const auto& defs = instrument::get_model_parameters();
		for (size_t i = 0; i < defs.size() && i < MAX_PARAMS; ++i)
		{
			int cc = paramToCC[i].load();
			if (cc >= 0)
			{
				auto* mapXml = learnXml->createNewChildElement("MAP");
				mapXml->setAttribute("id", defs[i].id);
				mapXml->setAttribute("cc", cc);
			}
		}
	}

	void loadFromXml(const juce::XmlElement& xml)
	{
		clearAll();
		if (auto* learnXml = xml.getChildByName("MIDI_LEARN"))
		{
			const auto& defs = instrument::get_model_parameters();
			for (auto* mapXml : learnXml->getChildIterator())
			{
				if (mapXml->hasTagName("MAP"))
				{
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
	}

private:
	std::atomic<int> learningParamIndex{ -1 };
	std::array<std::atomic<int>, MAX_PARAMS> paramToCC;
};