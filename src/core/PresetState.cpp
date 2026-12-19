// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetState.h"
#include "core/CoreConstants.hpp"
#include "core/VocalConstants.hpp"
#include "models/ExciterType.hpp"
#include "models/LfoTarget.hpp"
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		// An older patch that actually selected Voice keeps its sound.
		// Other patches should still start with the new clean choir.
		float missingValue(const juce::XmlElement &parameters, const ParamDef &definition)
		{
			const juce::String id(definition.id);
			if (id.endsWith(vocal::STYLE_ID))
			{
				const auto prefix = id.upToLastOccurrenceOf(vocal::STYLE_ID, false, false);
				const auto *exciter = parameters.getChildByAttribute(APVTS_PARAM_ID, prefix + "exciter");
				if (exciter && exciter->getDoubleAttribute(APVTS_PARAM_VALUE) == ExciterVoice)
					return vocal::Legacy;
			}
			return definition.defaultValue;
		}

		// LfoHarmonic came in before the LFO-to-LFO targets: a sound saved without the harmonic knob stored
		// those targets one index lower.
		void shiftLfoTargets(juce::XmlElement &parameters)
		{
			const juce::String harmonic(ParameterRegistry::modulePrefix(0) + vocal::HARMONIC_ID);
			if (parameters.getChildByAttribute(APVTS_PARAM_ID, harmonic) != nullptr)
				return;
			for (auto *param : parameters.getChildWithTagNameIterator(APVTS_PARAM_TAG))
			{
				const int target = param->getIntAttribute(APVTS_PARAM_VALUE);
				if (param->getStringAttribute(APVTS_PARAM_ID).endsWith("lfo_target") && target >= LfoHarmonic)
					param->setAttribute(APVTS_PARAM_VALUE, target + 1);
			}
		}

		void fillMissing(juce::XmlElement &parameters)
		{
			for (const auto &def : ParameterRegistry::definitions())
			{
				if (def.session || parameters.getChildByAttribute(APVTS_PARAM_ID, def.id) != nullptr)
					continue;
				auto *param = parameters.createNewChildElement(APVTS_PARAM_TAG);
				param->setAttribute(APVTS_PARAM_ID, def.id);
				param->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(missingValue(parameters, def)));
			}
		}
	}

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

	void PresetState::upgrade(juce::XmlElement &parameters)
	{
		shiftLfoTargets(parameters);
		fillMissing(parameters);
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
