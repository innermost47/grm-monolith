// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/FoldersTest.h"
#include <juce_core/juce_core.h>
#include <cstdio>
#include <map>

namespace grmtest
{
	namespace
	{
		constexpr int MOST = 40;
	}

	bool FoldersTest::run()
	{
		const juce::File source(GRM_SOURCE_DIR);
		std::map<juce::String, int> folders;
		std::map<juce::String, int> names; // one name, one file: an include or a note that names it is never in doubt
		for (const auto &root : {source, source.getSiblingFile("tests")})
			for (const auto &entry : juce::RangedDirectoryIterator(root, true, "*.cpp;*.h;*.hpp;*.inl"))
			{
				const auto file = entry.getFile();
				++folders[file.getParentDirectory().getRelativePathFrom(source.getParentDirectory()).replaceCharacter('\\', '/')];
				++names[file.getFileName()];
			}
		bool ok = folders.size() > 40;
		for (const auto &[folder, count] : folders)
			if (count > MOST)
			{
				std::printf("    %s holds %d files: more than %d, it is several subjects\n", folder.toRawUTF8(), count, MOST);
				ok = false;
			}
		for (const auto &[name, count] : names)
			if (count > 1)
			{
				std::printf("    %s is the name of %d files\n", name.toRawUTF8(), count);
				ok = false;
			}
		// Nothing lies beside the folders of its kind.
		for (const char *parent : {"src/core", "src/models", "src/widgets", "tests/cases", "tests/support", "tests/ui"})
			if (folders.count(parent) != 0)
			{
				std::printf("    %d files of %s are in none of its folders\n", folders[parent], parent);
				ok = false;
			}
		std::printf("    %d folders, %d files\n", static_cast<int>(folders.size()), static_cast<int>(names.size()));
		return ok;
	}
}
