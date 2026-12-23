// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/InstrumentNames.h"
#include "core/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		juce::String nameAttribute(int module) { return ParameterRegistry::modulePrefix(module) + "name"; }
		juce::String instrumentAttribute(int module) { return ParameterRegistry::modulePrefix(module) + "name_of"; }
	}

	GivenNames InstrumentNames::all() const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return names;
	}

	void InstrumentNames::set(const GivenNames &wanted)
	{
		const std::lock_guard<std::mutex> guard(lock);
		if (names == wanted)
			return;
		names = wanted;
		changes.fetch_add(1);
	}

	void InstrumentNames::give(int module, const GivenName &name)
	{
		auto wanted = all();
		const auto text = name.name.trim().substring(0, LONGEST);
		wanted.at(static_cast<std::size_t>(module)) = text.isEmpty() ? GivenName{} : GivenName{text, name.instrument};
		set(wanted);
	}

	juce::String InstrumentNames::given(int module, const juce::String &instrument) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		const auto &one = names.at(static_cast<std::size_t>(module));
		return one.instrument == instrument ? one.name : juce::String();
	}

	void InstrumentNames::write(juce::XmlElement &sound, const GivenNames &names)
	{
		for (int m = 0; m < NUM_MODULES; ++m)
			if (const auto &one = names[static_cast<std::size_t>(m)]; one.name.isNotEmpty())
			{
				sound.setAttribute(nameAttribute(m), one.name);
				sound.setAttribute(instrumentAttribute(m), one.instrument);
			}
	}

	GivenNames InstrumentNames::take(juce::XmlElement &sound)
	{
		GivenNames names;
		for (int m = 0; m < NUM_MODULES; ++m)
		{
			names[static_cast<std::size_t>(m)] = {sound.getStringAttribute(nameAttribute(m)), sound.getStringAttribute(instrumentAttribute(m))};
			sound.removeAttribute(nameAttribute(m));
			sound.removeAttribute(instrumentAttribute(m));
		}
		return names;
	}
}
