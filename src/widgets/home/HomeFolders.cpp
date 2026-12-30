// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeFolders.h"
#include "core/modules/ModuleSounds.h"
#include "core/projects/StandaloneSession.h"
#include "core/room/keys/RoomKeyLibrary.h"
#include "core/tuning/TuningLibrary.h"

HomeFolders::HomeFolders(instrument::StandaloneSession *itsSession) : alone(itsSession) { fill(); }

void HomeFolders::fillLater()
{
	const juce::Component::SafePointer<HomeFolders> safe(this);
	juce::MessageManager::callAsync([safe]
	{
		if (safe != nullptr)
			safe->fill();
	});
}

void HomeFolders::fill()
{
	clear();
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
	if (alone != nullptr)
	{
		place("Projects", instrument::ProjectManager::defaultFolder());
		place("Recordings", alone->recorder.folder());
		button("Change", [this]
		{
			files.ask(FileQuestion::For::Folder, "Where the takes go", alone->recorder.folder(), {}, [this](const juce::File &folder)
			{
				alone->recorder.choose(folder);
				fillLater();
			});
		}).setEnabled(!alone->recorder.isRecording());
	}
	place("Sounds", sounds);
	place("Sounds of a module", sounds.getChildFile(instrument::ModuleSounds::FOLDER));
	place("Scales", sounds.getChildFile(instrument::TuningLibrary::FOLDER));
	place("Key distances", sounds.getChildFile(instrument::RoomKeyLibrary::FOLDER));
	resized();
	repaint();
}
