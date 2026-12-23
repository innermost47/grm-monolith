// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "HomeFolders.h"
#include "../../core/ModuleSounds.h"
#include "../../core/ProjectManager.h"
#include "../../core/RoomKeyLibrary.h"
#include "../../core/TuningLibrary.h"

HomeFolders::HomeFolders(bool withProjects)
{
	const auto sounds = instrument::PresetLibrary::defaultFolder();
	const auto place = [this](const juce::String &name, const juce::File &folder)
	{
		line(name, folder.getFullPathName());
		button("Open", [folder]
		{
			if (folder.createDirectory())
				folder.startAsProcess();
		});
	};
	if (withProjects)
		place("Projects", instrument::ProjectManager::defaultFolder());
	place("Sounds", sounds);
	place("Sounds of a module", sounds.getChildFile(instrument::ModuleSounds::FOLDER));
	place("Scales", sounds.getChildFile(instrument::TuningLibrary::FOLDER));
	place("Key distances", sounds.getChildFile(instrument::RoomKeyLibrary::FOLDER));
}
