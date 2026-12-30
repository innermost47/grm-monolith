// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeDeletion.h"
#include "PluginProcessor.h"
#include "widgets/shell/Deletion.h"

void TakeDeletion::ask(UiContext &ui, juce::Component &owner, const juce::File &take, std::function<void(const juce::String &)> then)
{
	Deletion::ask(ui, owner, "Delete \"" + take.getFileNameWithoutExtension() + "\"?", "Its file goes to the trash of the computer, with what was made of it.", [&ui, take, then = std::move(then)]
	{
		if (auto *alone = ui.processor.standalone())
			then(alone->editing.remove(take));
	});
}
