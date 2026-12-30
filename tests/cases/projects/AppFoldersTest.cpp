// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "cases/projects/AppFoldersTest.h"
#include <cstdio>
#include "core/projects/AppFolders.h"

namespace grmtest
{
	namespace
	{
		bool expect(bool condition, const char *what)
		{
			std::printf("    [%s] %s\n", condition ? "ok" : "FAIL", what);
			return condition;
		}

		void put(const juce::File &file, const char *text)
		{
			file.getParentDirectory().createDirectory();
			file.replaceWithText(text);
		}
	}

	bool AppFoldersTest::run()
	{
		using instrument::AppFolders;
		const auto root = juce::File::createTempFile("grm-folders");
		const auto former = root.getChildFile("GRM Monolith"), now = root.getChildFile("GRMi Monolith");
		const auto sound = [](const juce::File &in, const char *name) { return in.getChildFile("Presets").getChildFile(name); };
		AppFolders::bringFolder(former, now);
		bool ok = expect(!now.exists(), "without a former folder, nothing is made");

		put(sound(former, "GRM Monolith.grmpreset"), "mine");
		put(sound(former, "Modules/Sitar.grmpreset"), "module");
		put(sound(former, "Both.grmpreset"), "old");
		put(former.getChildFile("GRM Monolith.settings"), "settings");
		put(former.getChildFile("Load/1.txt"), "trace");
		put(sound(now, "Both.grmpreset"), "new");
		AppFolders::bringFolder(former, now);
		ok &= expect(sound(now, "GRM Monolith.grmpreset").loadFileAsString() == "mine" && sound(now, "Modules/Sitar.grmpreset").loadFileAsString() == "module",
					 "the sounds follow, under their own names, those of the modules too");
		ok &= expect(now.getChildFile("GRMi Monolith.settings").loadFileAsString() == "settings", "the settings take the new name");
		ok &= expect(sound(now, "Both.grmpreset").loadFileAsString() == "new", "what is already there is not replaced");
		ok &= expect(!now.getChildFile("Load").exists(), "the traces of the load stay behind");
		ok &= expect(sound(former, "Both.grmpreset").loadFileAsString() == "old" && former.getChildFile("GRM Monolith.settings").existsAsFile(), "the former folder is as it was");

		sound(now, "Modules/Sitar.grmpreset").deleteFile();
		AppFolders::bringFolder(former, now);
		ok &= expect(!sound(now, "Modules/Sitar.grmpreset").exists(), "once only: a sound deleted since does not come back");

		AppFolders::bringFile(former.getChildFile("GRM Monolith.settings"), root.getChildFile("elsewhere/GRMi Monolith.settings"));
		ok &= expect(root.getChildFile("elsewhere/GRMi Monolith.settings").loadFileAsString() == "settings", "settings that stand on their own follow as well");
		root.deleteRecursively();
		return ok;
	}
}
