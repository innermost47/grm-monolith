// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/PresetState.h"
#include "core/CoreConstants.hpp"
#include "core/VocalConstants.hpp"
#include "core/MouthConstants.hpp"
#include "core/TemperamentConstants.hpp"
#include "core/player/Mouth.h"
#include "models/ExciterType.hpp"
#include "models/ModuleGeom.hpp"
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

		void add(juce::XmlElement &parameters, const juce::String &id, double value)
		{
			auto *param = parameters.createNewChildElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, id);
			param->setAttribute(APVTS_PARAM_VALUE, value);
		}

		// The one scale the plugin had goes to each module, counted from C as it was.
		void shareScale(juce::XmlElement &parameters)
		{
			for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			{
				const juce::String shared(temperament::degreeId(d));
				const auto *param = parameters.getChildByAttribute(APVTS_PARAM_ID, shared);
				if (param == nullptr)
					continue;
				for (int m = 0; m < NUM_MODULES; ++m)
					if (const auto own = juce::String(ParameterRegistry::modulePrefix(m)) + shared; parameters.getChildByAttribute(APVTS_PARAM_ID, own) == nullptr)
						add(parameters, own, param->getDoubleAttribute(APVTS_PARAM_VALUE));
			}
		}

		// A target added before the LFO-to-LFO ones: a sound saved without its knob stored those one index lower.
		void shiftLfoTargets(juce::XmlElement &parameters, const char *knob, int added)
		{
			const juce::String id(ParameterRegistry::modulePrefix(0) + knob);
			if (parameters.getChildByAttribute(APVTS_PARAM_ID, id) != nullptr)
				return;
			for (auto *param : parameters.getChildWithTagNameIterator(APVTS_PARAM_TAG))
			{
				const int target = param->getIntAttribute(APVTS_PARAM_VALUE);
				if (param->getStringAttribute(APVTS_PARAM_ID).endsWith("lfo_target") && target >= added)
					param->setAttribute(APVTS_PARAM_VALUE, target + 1);
			}
		}

		// A sound saved with a vowel knob, a sung mouth's or that of lips on an instrument: its organs go where that vowel
		// puts them, and an LFO on the vowel moves the one that travels most there.
		void openMouths(juce::XmlElement &parameters)
		{
			constexpr double NEARBY = 0.05;
			for (int module = 0; module < NUM_MODULES; ++module)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(module));
				const auto find = [&](const juce::String &suffix) { return parameters.getChildByAttribute(APVTS_PARAM_ID, prefix + suffix); };
				const auto is = [&](const char *suffix, int value)
				{
					const auto *param = find(suffix);
					return param != nullptr && param->getIntAttribute(APVTS_PARAM_VALUE) == value;
				};
				const bool sung = is("geom", GEOM_VOCAL_TRACT);
				if ((!sung && !is("exciter", ExciterLips)) || find(mouth::of(LfoJaw).id) != nullptr)
					continue;
				const auto *shape = find(sung ? "shape" : LIPS_VOWEL_ID);
				const double vowel = shape != nullptr ? shape->getDoubleAttribute(APVTS_PARAM_VALUE) : 0.0;
				auto place = Mouth::vowel(vowel), under = Mouth::vowel(vowel - NEARBY), over = Mouth::vowel(vowel + NEARBY);
				const double span = std::min(vowel + NEARBY, 1.0) - std::max(vowel - NEARBY, 0.0);
				int busiest = LfoTongue;
				double travel = 0.0;
				for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
				{
					add(parameters, prefix + mouth::of(t).id, *place.organ(t));
					if (const double way = std::abs(*over.organ(t) - *under.organ(t)) / span; way > travel)
					{
						travel = way;
						busiest = t;
					}
				}
				for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				{
					const juce::String lfo(ParameterRegistry::lfoPrefix("", slot));
					auto *target = find(lfo + "lfo_target");
					if (target == nullptr)
						continue;
					const int moved = target->getIntAttribute(APVTS_PARAM_VALUE);
					if (moved == LfoMouth || moved == LfoVowelAmount) // the size of the mouth, and how much of it was heard
						target->setAttribute(APVTS_PARAM_VALUE, moved == LfoMouth ? LfoJaw : LfoTongueHeight);
					if (moved != (sung ? LfoShape : LfoVowel))
						continue;
					target->setAttribute(APVTS_PARAM_VALUE, busiest);
					if (auto *depth = find(lfo + "lfo_depth"))
						depth->setAttribute(APVTS_PARAM_VALUE, std::min(1.0, travel * depth->getDoubleAttribute(APVTS_PARAM_VALUE)));
				}
			}
		}

		void fillMissing(juce::XmlElement &parameters)
		{
			for (const auto &def : ParameterRegistry::definitions())
			{
				if (def.session || parameters.getChildByAttribute(APVTS_PARAM_ID, def.id) != nullptr)
					continue;
				add(parameters, def.id, static_cast<double>(missingValue(parameters, def)));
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
		// In the order the targets were added.
		shiftLfoTargets(parameters, vocal::HARMONIC_ID, LfoHarmonic);
		shiftLfoTargets(parameters, LIPS_MOUTH_ID, LfoMouth);
		for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
			shiftLfoTargets(parameters, mouth::of(t).id, t);
		shiftLfoTargets(parameters, LIPS_SHUT_ID, LfoShut);
		openMouths(parameters);
		shareScale(parameters);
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
