// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/player/speech/SyllableSigns.h"
#include "core/player/speech/SpokenSounds.h"

namespace instrument
{
	namespace
	{
		constexpr juce::juce_wchar PUFF = 0x2b0, LONG = 0x2d0, AT = '@';

		juce::String signOf(const Syllable::Sound &sound)
		{
			auto sign = juce::String::fromUTF8(SpokenSounds::at(sound.which).symbol);
			if (sound.puffed)
				sign << juce::String::charToString(PUFF);
			if (sound.drawn)
				sign << juce::String::charToString(LONG);
			if (sound.placed)
				sign << juce::String::charToString(AT) << static_cast<int>(sound.spot.across) << "," << static_cast<int>(sound.spot.down);
			if (sound.shape >= 0)
				sign << ":" << static_cast<int>(sound.shape);
			return sign;
		}

		Syllable::Sound soundOf(juce::String sign)
		{
			Syllable::Sound sound;
			const auto shape = sign.fromLastOccurrenceOf(":", false, false);
			if (shape.isNotEmpty() && shape.length() <= 3 && shape.containsOnly("0123456789") && shape.getIntValue() <= 100)
			{
				sound.shape = static_cast<std::int8_t>(shape.getIntValue());
				sign = sign.upToLastOccurrenceOf(":", false, false);
			}
			if (const auto spot = sign.fromFirstOccurrenceOf(juce::String::charToString(AT), false, false); spot.isNotEmpty())
			{
				sound.placed = true;
				sound.spot = {static_cast<std::uint8_t>(juce::jlimit(0, 255, spot.getIntValue())), static_cast<std::uint8_t>(juce::jlimit(0, 255, spot.fromFirstOccurrenceOf(",", false, false).getIntValue()))};
				sign = sign.upToFirstOccurrenceOf(juce::String::charToString(AT), false, false);
			}
			sound.drawn = sign.containsChar(LONG);
			sound.puffed = sign.containsChar(PUFF);
			sound.which = static_cast<std::int8_t>(SpokenSounds::find(sign.removeCharacters(juce::String::charToString(LONG) + juce::String::charToString(PUFF)).toRawUTF8()));
			return sound;
		}
	}

	juce::String SyllableSigns::write(const Syllable &syllable)
	{
		juce::StringArray groups;
		for (const auto *group : {&syllable.before, &syllable.vowels, &syllable.after})
		{
			juce::StringArray signs;
			for (const auto &sound : *group)
				if (sound.which >= 0)
					signs.add(signOf(sound));
			groups.add(signs.joinIntoString(" "));
		}
		return groups.joinIntoString("|");
	}

	Syllable SyllableSigns::read(const juce::String &signs)
	{
		Syllable syllable;
		const auto groups = juce::StringArray::fromTokens(signs, "|", "");
		int index = 0;
		for (auto *group : {&syllable.before, &syllable.vowels, &syllable.after})
		{
			std::size_t count = 0;
			for (const auto &sign : juce::StringArray::fromTokens(groups[index++], " ", ""))
				if (const auto sound = sign.isEmpty() ? Syllable::Sound{} : soundOf(sign); sound.which >= 0 && count < group->size() && SpokenSounds::at(sound.which).vowel == (group == &syllable.vowels))
					(*group)[count++] = sound;
		}
		return syllable;
	}
}
