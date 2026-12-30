// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/modules/InstrumentNames.h"
#include "core/modules/ParameterRegistry.h"

namespace instrument
{
	namespace
	{
		constexpr const char *NAME = "name", *NAME_OF = "name_of";
		constexpr const char *LIBRARY = "library_", *PERSONAL = "library_personal";

		// Every name with the prefix of its attributes.
		template <class Names, class Tell, class Origin>
		void each(Names &names, Tell tell, Origin origin)
		{
			for (int m = 0; m < NUM_MODULES; ++m)
			{
				auto &module = names[static_cast<std::size_t>(m)];
				const juce::String prefix(ParameterRegistry::modulePrefix(m));
				tell(prefix, module.instrument);
				tell(prefix + LIBRARY, module.librarySound);
				origin(prefix + PERSONAL, module.personal);
				for (int pad = 0; pad < DRUM_PADS; ++pad)
					tell(prefix + "pad" + juce::String(pad + 1) + "_", module.pads[static_cast<std::size_t>(pad)]);
			}
		}

		GivenName tidy(const GivenName &name, int longest)
		{
			const auto text = name.name.trim().substring(0, longest);
			return text.isEmpty() ? GivenName{} : GivenName{text, name.instrument};
		}

		juce::String nameOf(const GivenName &given, const juce::String &wanted) { return given.instrument == wanted ? given.name : juce::String(); }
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

	ModuleNames InstrumentNames::of(int module) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return names.at(static_cast<std::size_t>(module));
	}

	void InstrumentNames::give(int module, const GivenName &name, const juce::String &sound)
	{
		auto wanted = all();
		auto &part = wanted.at(static_cast<std::size_t>(module));
		part.instrument = tidy(name, LONGEST);
		if (sound.isNotEmpty())
		{
			part.librarySound = {sound, name.instrument};
			part.personal = name.name.isNotEmpty();
		}
		set(wanted);
	}

	void InstrumentNames::givePad(int module, int pad, const GivenName &name)
	{
		auto wanted = all();
		wanted.at(static_cast<std::size_t>(module)).pads.at(static_cast<std::size_t>(pad)) = tidy(name, LONGEST_PAD);
		set(wanted);
	}

	juce::String InstrumentNames::given(int module, const juce::String &instrument) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return nameOf(names.at(static_cast<std::size_t>(module)).instrument, instrument);
	}

	juce::String InstrumentNames::givenPad(int module, int pad, const juce::String &stroke) const
	{
		const std::lock_guard<std::mutex> guard(lock);
		return nameOf(names.at(static_cast<std::size_t>(module)).pads.at(static_cast<std::size_t>(pad)), stroke);
	}

	void InstrumentNames::write(juce::XmlElement &sound, const GivenNames &names)
	{
		each(names, [&sound](const juce::String &prefix, const GivenName &one)
		{
			if (one.name.isEmpty())
				return;
			sound.setAttribute(prefix + NAME, one.name);
			sound.setAttribute(prefix + NAME_OF, one.instrument);
		}, [&sound](const juce::String &key, bool personal)
		{
			if (personal)
				sound.setAttribute(key, true);
		});
	}

	GivenNames InstrumentNames::take(juce::XmlElement &sound)
	{
		GivenNames names;
		each(names, [&sound](const juce::String &prefix, GivenName &one)
		{
			one = {sound.getStringAttribute(prefix + NAME), sound.getStringAttribute(prefix + NAME_OF)};
			sound.removeAttribute(prefix + NAME);
			sound.removeAttribute(prefix + NAME_OF);
		}, [&sound](const juce::String &key, bool &personal)
		{
			personal = sound.getBoolAttribute(key);
			sound.removeAttribute(key);
		});
		return names;
	}
}
