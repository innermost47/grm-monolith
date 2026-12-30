// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/projects/FileQuestion.h"

void FileQuestion::ask(For what, const juce::String &title, const juce::File &first, const juce::String &pattern, Then then)
{
	const auto give = [then = std::move(then)](const juce::File &file)
	{
		if (file != juce::File())
			then(file);
	};
	if (answer)
		return give(answer(what, first));
	using Flags = juce::FileBrowserComponent;
	chooser = std::make_unique<juce::FileChooser>(title, first, pattern);
	chooser->launchAsync(what == For::Folder ? Flags::openMode | Flags::canSelectDirectories : Flags::canSelectFiles | (what == For::Saving ? Flags::saveMode | Flags::warnAboutOverwriting : Flags::openMode),
						 [give](const juce::FileChooser &asked) { give(asked.getResult()); });
}
