// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/recording/TakeNames.h"
#include "core/recording/RecordingConstants.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *UNTITLED = "Untitled";
		constexpr int STAMP_LENGTH = 19;

		// Windows keeps these for its devices, whatever comes after the first point.
		bool reserved(const juce::String &name)
		{
			const auto head = name.upToFirstOccurrenceOf(".", false, false).trim().toUpperCase();
			return juce::StringArray{"CON", "PRN", "AUX", "NUL"}.contains(head) || (head.length() == 4 && (head.startsWith("COM") || head.startsWith("LPT")) && juce::CharacterFunctions::isDigit(head[3]));
		}

		// "2026-12-30 14-05-12", as it was at that place.
		juce::Time stampOf(const juce::String &text)
		{
			if (text.length() < STAMP_LENGTH || !text.substring(0, STAMP_LENGTH).containsOnly("0123456789- "))
				return {};
			const auto part = [&](int from, int count) { return text.substring(from, from + count).getIntValue(); };
			return {part(0, 4), part(5, 2) - 1, part(8, 2), part(11, 2), part(14, 2), part(17, 2)};
		}
	}

	juce::String TakeNames::legal(const juce::String &wanted)
	{
		juce::String name;
		for (auto at = wanted.getCharPointer(); !at.isEmpty(); ++at)
			name += *at < 32 || juce::String("<>:\"/\\|?*").containsChar(*at) ? juce::juce_wchar(' ') : *at;
		name = juce::StringArray::fromTokens(name, " ", "").joinIntoString(" ").trim();
		while (name.contains("  "))
			name = name.replace("  ", " ");
		name = name.substring(0, recording::LONGEST_NAME).trimEnd();
		while (name.endsWithChar('.') || name.endsWithChar(' ')) // Windows drops them in silence
			name = name.dropLastCharacters(1);
		return reserved(name) ? name + "_" : name;
	}

	juce::File TakeNames::fresh(const juce::File &folder, const juce::String &project, juce::Time now, const juce::String &extension)
	{
		const auto kept = legal(project), name = kept.isEmpty() ? juce::String(UNTITLED) : kept;
		const auto place = folder.getChildFile(name);
		const auto base = name + " " + now.formatted(STAMP);
		auto file = place.getChildFile(base + extension);
		for (int number = 2; file.exists(); ++number)
			file = place.getChildFile(base + " (" + juce::String(number) + ")" + extension);
		return file;
	}

	juce::String TakeNames::told(const juce::File &take, const juce::String &project, juce::Time now)
	{
		const auto name = take.getFileNameWithoutExtension(), from = take.getParentDirectory().getFileName();
		if (!name.startsWith(from + " "))
			return name;
		const auto rest = name.substring(from.length() + 1);
		const auto played = stampOf(rest);
		if (played == juce::Time())
			return name;
		const auto day = [](juce::Time time) { return juce::Time(time.getYear(), time.getMonth(), time.getDayOfMonth(), 12, 0); };
		const auto ago = juce::roundToInt((day(now) - day(played)).inDays());
		const auto when = (ago == 0 ? juce::String("Today") : ago == 1 ? juce::String("Yesterday") : played.formatted("%Y-%m-%d")) + ", " + played.formatted("%H:%M") + rest.substring(STAMP_LENGTH);
		const auto mine = legal(project);
		return from == (mine.isEmpty() ? juce::String(UNTITLED) : mine) ? when : from + ", " + when;
	}

	juce::String TakeNames::rename(const juce::File &take, const juce::String &wanted, juce::File &renamed)
	{
		renamed = take;
		const auto name = legal(wanted);
		if (name.isEmpty() || name == take.getFileNameWithoutExtension())
			return {};
		const auto target = take.getSiblingFile(name + take.getFileExtension());
		if (target != take && target.exists())
			return "Another take is already called \"" + name + "\".";
		if (!take.moveFileTo(target))
			return "\"" + take.getFileNameWithoutExtension() + "\" could not be renamed.";
		renamed = target;
		return {};
	}
}
