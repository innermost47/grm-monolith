// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "core/projects/AppFolders.h"
#include "core/projects/Identity.hpp"

namespace instrument
{
	namespace
	{
		constexpr const char *DONE = "brought-over", *TRACES = "Load"; // of LoadTrace: big, and only of use where they were taken

		juce::File under(juce::File::SpecialLocationType place, const char *name) { return juce::File::getSpecialLocation(place).getChildFile(name); }

		bool copyMissing(const juce::File &from, const juce::File &to)
		{
			return to.exists() || (to.getParentDirectory().createDirectory().wasOk() && from.copyFileTo(to));
		}
	}

	juce::File AppFolders::data() { return under(juce::File::userApplicationDataDirectory, identity::NAME); }

	juce::File AppFolders::documents()
	{
		const auto former = under(juce::File::userDocumentsDirectory, identity::FORMER_NAME);
		return former.isDirectory() ? former : under(juce::File::userDocumentsDirectory, identity::NAME);
	}

	void AppFolders::bringOver() { bringFolder(under(juce::File::userApplicationDataDirectory, identity::FORMER_NAME), data()); }

	void AppFolders::bringFolder(const juce::File &former, const juce::File &now)
	{
		const auto done = now.getChildFile(DONE);
		if (done.exists() || !former.isDirectory())
			return;
		bool ok = now.createDirectory().wasOk();
		for (const auto &one : former.findChildFiles(juce::File::findFiles, true))
		{
			const auto place = one.getRelativePathFrom(former);
			if (place.startsWith(juce::String(TRACES) + juce::File::getSeparatorString()))
				continue;
			// Its own settings are called after the plugin; a sound keeps the name it was given.
			const bool settings = one.getFileName() == juce::String(identity::FORMER_NAME) + ".settings";
			ok &= copyMissing(one, now.getChildFile(settings ? juce::String(identity::NAME) + ".settings" : place));
		}
		if (ok)
			done.create(); // else the next start tries again
	}

	void AppFolders::bringFile(const juce::File &former, const juce::File &now)
	{
		if (former.existsAsFile())
			copyMissing(former, now);
	}
}
