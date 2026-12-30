// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/PresetState.h"
#include "core/engine/CoreConstants.hpp"
#include "core/gestures/GestureConstants.hpp"
#include "core/winds/BreathKnobs.hpp"
#include "core/winds/FluteConstants.hpp"
#include "core/winds/Flutes.h"
#include "core/winds/LipWheels.hpp"
#include "core/winds/VocalConstants.hpp"
#include "core/winds/MouthConstants.hpp"
#include "core/tuning/TemperamentConstants.hpp"
#include "core/player/Mouth.h"
#include "models/bodies/ExciterType.hpp"
#include "models/bodies/ModuleGeom.hpp"
#include "models/gestures/LfoTarget.hpp"
#include "core/modules/ParameterRegistry.h"
#include "core/scenes/SavedParameters.h"

namespace instrument
{
	namespace
	{
		// An older patch that actually selected Voice keeps its sound.
		// Other patches should still start with the new clean choir.
		float missingValue(const SavedParameters &sound, const ParamDef &definition)
		{
			const juce::String id(definition.id);
			if (id.endsWith(vocal::STYLE_ID))
			{
				const auto prefix = id.upToLastOccurrenceOf(vocal::STYLE_ID, false, false);
				if (sound.value(prefix + "exciter", 0.0) == ExciterVoice)
					return vocal::Legacy;
			}
			return definition.defaultValue;
		}

		// A flute saved while its list held what it is made of: that goes to its knobs, and its wheel does what it did.
		void openFlutes(SavedParameters &sound)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(m));
				if (sound.find(prefix + flutes::PIPES_ID) != nullptr)
					continue;
				const auto &jet = flutes::SPECS[juce::jlimit(0, FluteCount - 1, juce::roundToInt(sound.value(prefix + flutes::PARAMETER, FluteFree)))].jet;
				for (const auto &knob : flutes::JET)
					sound.add(prefix + knob.id, jet.*knob.value * knob.shown);
				sound.add(prefix + flutes::PIPES_ID, jet.pipes);
				if (sound.find(prefix + flutes::WHEEL_ID) == nullptr)
					sound.add(prefix + flutes::WHEEL_ID, 0.0);
			}
		}

		// Notes tied on a flute slid all the same way, and the wheels bent whatever the lips blow: they still do, on knobs that show it.
		void openHands(SavedParameters &sound)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(m));
				const auto keep = [&](const char *id, double was)
				{
					if (sound.find(prefix + id) == nullptr) // each on its own: a sound only holds what it changes
						sound.add(prefix + id, was);
				};
				const int exciter = juce::roundToInt(sound.value(prefix + "exciter", 0.0));
				if (Flutes::is(juce::roundToInt(sound.value(prefix + "geom", 0.0)), exciter, juce::roundToInt(sound.value(prefix + flutes::PARAMETER, FluteFree))))
					keep(flutes::SLIDE.id, flutes::OLDER_SLIDE * flutes::SLIDE.shown);
				if (exciter == ExciterLips)
				{
					keep(lipwheels::WHEEL_ID, static_cast<double>(lipwheels::Vibrato));
					keep(lipwheels::PITCH_WHEEL_ID, 0.0);
				}
			}
		}

		// The one scale the plugin had goes to each module, counted from C as it was.
		void shareScale(SavedParameters &sound)
		{
			for (int d = 0; d < OCTAVE_SEMITONES; ++d)
			{
				const juce::String shared(temperament::degreeId(d));
				if (sound.find(shared) == nullptr)
					continue;
				for (int m = 0; m < NUM_MODULES; ++m)
					if (const auto own = juce::String(ParameterRegistry::modulePrefix(m)) + shared; sound.find(own) == nullptr)
						sound.add(own, sound.value(shared, 0.0));
			}
		}

		// A target added before the LFO-to-LFO ones: a sound saved without its knob stored those one index lower.
		void shiftLfoTargets(SavedParameters &sound, const char *knob, int added)
		{
			if (sound.find(juce::String(ParameterRegistry::modulePrefix(0)) + knob) != nullptr)
				return;
			for (const auto &[id, param] : sound)
				if (const int target = param->getIntAttribute(APVTS_PARAM_VALUE); id.trimCharactersAtEnd("0123456789").endsWith(gestures::TARGET_ID) && target >= added)
					param->setAttribute(APVTS_PARAM_VALUE, target + 1);
		}

		// A sound saved with a vowel knob, a sung mouth's or that of lips on an instrument: its organs go where that vowel
		// puts them, and an LFO on the vowel moves the one that travels most there.
		void openMouths(SavedParameters &sound)
		{
			constexpr double NEARBY = 0.05;
			for (int module = 0; module < NUM_MODULES; ++module)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(module));
				const auto find = [&](const juce::String &suffix) { return sound.find(prefix + suffix); };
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
					sound.add(prefix + mouth::of(t).id, *place.organ(t));
					if (const double way = std::abs(*over.organ(t) - *under.organ(t)) / span; way > travel)
					{
						travel = way;
						busiest = t;
					}
				}
				for (int slot = 0; slot < LFOS_PER_MODULE; ++slot)
				{
					const juce::String lfo(ParameterRegistry::lfoPrefix("", slot));
					auto *target = find(lfo + gestures::TARGET_ID);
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

		// Two modules used to start switched off with their level at zero: once given a body, they stayed silent.
		void raiseSilentModules(SavedParameters &sound)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				const juce::String prefix(ParameterRegistry::modulePrefix(m));
				if (auto *level = sound.find(prefix + "out_mix"); level != nullptr && sound.value(prefix + "geom", GEOM_OFF) == GEOM_OFF &&
					level->getDoubleAttribute(APVTS_PARAM_VALUE) == 0.0)
					level->setAttribute(APVTS_PARAM_VALUE, static_cast<double>(ParameterRegistry::defaults().get((prefix + "out_mix").toStdString(), 0.0f)));
			}
		}

		void fillMissing(SavedParameters &sound)
		{
			for (const auto &def : ParameterRegistry::definitions())
				if (!def.session && sound.find(def.id) == nullptr)
					sound.add(def.id, static_cast<double>(missingValue(sound, def)));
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
		SavedParameters sound(parameters);
		// In the order the targets were added.
		shiftLfoTargets(sound, vocal::HARMONIC_ID, LfoHarmonic);
		shiftLfoTargets(sound, LIPS_MOUTH_ID, LfoMouth);
		for (int t = LfoJaw; t < LfoJaw + mouth::COUNT; ++t)
			shiftLfoTargets(sound, mouth::of(t).id, t);
		shiftLfoTargets(sound, LIPS_SHUT_ID, LfoShut);
		openMouths(sound);
		openFlutes(sound);
		openHands(sound);
		shareScale(sound);
		raiseSilentModules(sound);
		fillMissing(sound);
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
