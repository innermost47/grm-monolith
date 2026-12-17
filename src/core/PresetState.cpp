// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetState.h"
#include "core/CoreConstants.hpp"
#include "core/ParameterRegistry.h"

namespace instrument
{
	std::unique_ptr<juce::XmlElement> PresetState::sound(const juce::XmlElement &parameters)
	{
		auto xml = std::make_unique<juce::XmlElement>(parameters);
		juce::Array<juce::XmlElement *> sessionParams;
		for (auto *param : xml->getChildWithTagNameIterator(APVTS_PARAM_TAG))
			if (ParameterRegistry::isSession(param->getStringAttribute(APVTS_PARAM_ID).toStdString()))
				sessionParams.add(param);
		for (auto *param : sessionParams)
			xml->removeChildElement(param, true);
		return xml;
	}

	void PresetState::fillMissingSoundParameters(juce::XmlElement &parameters)
	{
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (def.session || parameters.getChildByAttribute(APVTS_PARAM_ID, def.id) != nullptr)
				continue;
			auto *param = parameters.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, def.id);
			param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(def.defaultValue));
		}
	}

	void PresetState::keepSession(juce::XmlElement &preset, const juce::XmlElement &current)
	{
		for (const auto &def : ParameterRegistry::definitions())
		{
			if (!def.session)
				continue;
			const auto *now = current.getChildByAttribute(APVTS_PARAM_ID, def.id);
			auto *param = preset.getChildByAttribute(APVTS_PARAM_ID, def.id);
			if (now == nullptr)
			{
				if (param != nullptr)
					preset.removeChildElement(param, true);
				continue;
			}
			if (param == nullptr)
				param = preset.createNewChildElement(APVTS_PARAM_TAG);
			*param = *now;
		}
	}
}
