// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "core/mix/InputConstants.hpp"
#include <juce_core/juce_core.h>
#include <atomic>

namespace instrument
{
	// Part of the project, independent of the instrument preset and of the physical bus names.
	class InputNames
	{
	public:
		juce::String label(int p) const
		{
			if (!input::external(p))
				return input::name(p);
			const juce::ScopedLock guard(lock);
			return names[p - place::FIRST_INPUT].isEmpty() ? juce::String(input::name(p)) : names[p - place::FIRST_INPUT];
		}

		void set(int p, const juce::String &text)
		{
			if (!input::external(p))
				return;
			const juce::ScopedLock guard(lock);
			const auto cleaned = text.removeCharacters("\r\n\t").trim().substring(0, 32);
			names[p - place::FIRST_INPUT] = cleaned == input::name(p) ? juce::String() : cleaned;
			++revision;
		}

		bool changed(unsigned &seen) const
		{
			const auto now = revision.load();
			return std::exchange(seen, now) != now;
		}

		void write(juce::XmlElement &xml) const
		{
			const juce::ScopedLock guard(lock);
			for (int i = 0; i < input::COUNT; ++i)
				if (names[i].isNotEmpty())
					xml.setAttribute(key(i), names[i]);
		}

		void take(juce::XmlElement &xml)
		{
			for (int i = 0; i < input::COUNT; ++i)
			{
				set(place::FIRST_INPUT + i, xml.getStringAttribute(key(i)));
				xml.removeAttribute(key(i));
			}
		}

	private:
		static juce::String key(int i) { return "inputName" + juce::String(i + 1); }
		juce::CriticalSection lock;
		juce::String names[input::COUNT];
		std::atomic<unsigned> revision{0};
	};
}
