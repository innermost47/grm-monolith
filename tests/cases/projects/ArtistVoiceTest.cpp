// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/ArtistVoiceTest.h"
#include <juce_core/juce_core.h>
#include <cstdio>

namespace grmtest
{
	namespace
	{
		// What stands between quotes on a line, comments left out.
		juce::StringArray quoted(const juce::String &line)
		{
			juce::StringArray texts;
			juce::String text;
			bool inside = false;
			for (auto at = line.getCharPointer(); !at.isEmpty(); ++at)
			{
				const auto c = *at;
				if (inside && c == '\\' && at[1] != 0)
				{
					++at;
					text << ' ';
				}
				else if (c == '"')
				{
					if (inside)
						texts.add(text);
					text.clear();
					inside = !inside;
				}
				else if (inside)
					text << juce::String::charToString(c);
				else if (c == '/' && at[1] == '/')
					break;
			}
			return texts;
		}

		bool addresses(const juce::String &text)
		{
			if (text.startsWith("User-Agent:")) // said to a server
				return false;
			for (const auto *word : {"you", "your", "yours", "yourself", "me", "my", "user", "users", "composer", "composer's"})
				if (text.containsWholeWordIgnoreCase(word))
					return true;
			return false;
		}

		int spoken(const juce::File &file, bool code)
		{
			juce::StringArray lines;
			file.readLines(lines);
			int count = 0;
			for (int i = 0; i < lines.size(); ++i)
				for (const auto &text : code ? quoted(lines[i]) : juce::StringArray(lines[i]))
					if (addresses(text))
					{
						std::printf("    %s:%d says \"%s\"\n", file.getFileName().toRawUTF8(), i + 1, text.trim().substring(0, 90).toRawUTF8());
						++count;
					}
			return count;
		}
	}

	bool ArtistVoiceTest::run()
	{
		int addressed = 0, files = 0;
		for (const auto &entry : juce::RangedDirectoryIterator(juce::File(GRM_SOURCE_DIR), true, "*.cpp;*.h;*.hpp"))
		{
			if (entry.getFile().getFileName() == "EnglishSpelling.cpp") // words of songs that a singer can read: the application says none of them
				continue;
			addressed += spoken(entry.getFile(), true);
			++files;
		}
		for (const auto &entry : juce::RangedDirectoryIterator(juce::File(GRM_DEMOS_DIR), false, "*.grmdemo"))
		{
			addressed += spoken(entry.getFile(), false);
			++files;
		}
		std::printf("    %d files read, %d texts that address someone\n", files, addressed);
		return files > 100 && addressed == 0;
	}
}
