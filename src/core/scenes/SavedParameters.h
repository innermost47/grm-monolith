// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <unordered_map>
#include <juce_core/juce_core.h>
#include "core/engine/CoreConstants.hpp"

namespace instrument
{
	// The parameters of a saved sound (<PARAM id value/>), each found at once by its id: a sound holds more than a thousand of
	// them, and reading them all by a search each would cost their square.
	class SavedParameters
	{
	public:
		explicit SavedParameters(juce::XmlElement &saved) : sound(saved)
		{
			known.reserve(static_cast<std::size_t>(2 * saved.getNumChildElements()));
			for (auto *param : sound.getChildWithTagNameIterator(APVTS_PARAM_TAG))
				known.emplace(param->getStringAttribute(APVTS_PARAM_ID), param);
		}

		juce::XmlElement *find(const juce::String &id) const
		{
			const auto found = known.find(id);
			return found != known.end() ? found->second : nullptr;
		}
		double value(const juce::String &id, double otherwise) const
		{
			const auto *param = find(id);
			return param != nullptr ? param->getDoubleAttribute(APVTS_PARAM_VALUE, otherwise) : otherwise;
		}
		void add(const juce::String &id, double value)
		{
			auto *param = new juce::XmlElement(APVTS_PARAM_TAG);
			param->setAttribute(APVTS_PARAM_ID, id);
			param->setAttribute(APVTS_PARAM_VALUE, value);
			sound.prependChildElement(param); // which owns it; at the end, it would walk through all of them
			known.emplace(id, param);
		}
		const juce::XmlElement &element() const { return sound; }
		auto begin() const { return known.begin(); }
		auto end() const { return known.end(); }

	private:
		juce::XmlElement &sound;
		std::unordered_map<juce::String, juce::XmlElement *> known;
	};
}
