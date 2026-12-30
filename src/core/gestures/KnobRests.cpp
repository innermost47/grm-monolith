// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/gestures/KnobRests.h"
#include <unordered_map>
#include "core/engine/CoreConstants.hpp"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr const char *REST = "rest", *MARK = "rests";

		const std::unordered_map<std::string, std::size_t> &places()
		{
			static const auto all = []
			{
				std::unordered_map<std::string, std::size_t> found;
				const auto &defs = ParameterRegistry::definitions();
				for (std::size_t i = 0; i < defs.size(); ++i)
					found.emplace(defs[i].id, i);
				return found;
			}();
			return all;
		}

		KnobRests::Values defaults()
		{
			KnobRests::Values values;
			for (const auto &def : ParameterRegistry::definitions())
				values.push_back(def.defaultValue);
			return values;
		}

		// Calls `read` with each parameter of the sound and its place in the registry.
		template <class Element, class Read>
		void each(Element &sound, Read read)
		{
			for (auto *param : sound.getChildWithTagNameIterator(APVTS_PARAM_TAG))
				if (const auto place = places().find(param->getStringAttribute(APVTS_PARAM_ID).toStdString()); place != places().end())
					read(*param, place->second);
		}
	}

	KnobRests::KnobRests() : values(defaults()) {}

	KnobRests::Values KnobRests::all() const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return values;
	}

	void KnobRests::set(const Values &wanted)
	{
		const std::lock_guard<std::mutex> guard(lock);
		if (wanted.size() == values.size())
			values = wanted;
	}

	void KnobRests::put(const std::string &id, float value)
	{
		const std::lock_guard<std::mutex> guard(lock);
		if (const auto place = places().find(id); place != places().end())
			values[place->second] = value;
	}

	float KnobRests::of(const std::string &id) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		const auto place = places().find(id);
		return place != places().end() ? values[place->second] : 0.0f;
	}

	void KnobRests::write(juce::XmlElement &sound, const Values &values)
	{
		if (values.size() != ParameterRegistry::definitions().size())
			return;
		sound.setAttribute(MARK, 1);
		each(sound, [&values](juce::XmlElement &param, std::size_t place)
		{
			if (static_cast<float>(param.getDoubleAttribute(APVTS_PARAM_VALUE)) != values[place])
				param.setAttribute(REST, static_cast<double>(values[place]));
		});
	}

	bool KnobRests::isIn(const juce::XmlElement &sound) { return sound.hasAttribute(MARK); }

	KnobRests::Values KnobRests::take(juce::XmlElement &sound)
	{
		auto values = defaults();
		sound.removeAttribute(MARK);
		each(sound, [&values](juce::XmlElement &param, std::size_t place)
		{
			values[place] = static_cast<float>(param.getDoubleAttribute(REST, param.getDoubleAttribute(APVTS_PARAM_VALUE)));
			param.removeAttribute(REST);
		});
		return values;
	}

	KnobRests::Values KnobRests::of(const juce::XmlElement &sound)
	{
		auto values = defaults();
		each(sound, [&values](const juce::XmlElement &param, std::size_t place) { values[place] = static_cast<float>(param.getDoubleAttribute(APVTS_PARAM_VALUE)); });
		return values;
	}
}
