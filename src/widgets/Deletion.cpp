// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Deletion.h"
#include "../PluginProcessor.h"

Deletion::Then Deletion::guarded(juce::Component &owner, Then then)
{
	return [safe = juce::Component::SafePointer<juce::Component>(&owner), then = std::move(then)]
	{
		if (safe != nullptr)
			then();
	};
}

void Deletion::ask(UiContext &ui, juce::Component &owner, const juce::String &title, const juce::String &message, Then then, const juce::String &button)
{
	ui.present(Modal::choice(title, message, button, guarded(owner, std::move(then))));
}

void Deletion::askDetail(UiContext &ui, juce::Component &owner, const juce::String &title, const juce::String &message, Then then)
{
	auto &kept = ui.processor.preferences();
	if (!kept.asksForDetails())
		return then();
	auto silent = std::make_shared<juce::Component::SafePointer<juce::ToggleButton>>(); // it comes after the button that reads it
	auto shown = Modal::choice(title, message, "Delete", [silent, &kept, then = guarded(owner, std::move(then))]
	{
		if (*silent != nullptr && (*silent)->getToggleState())
			kept.askForDetails(false);
		then();
	});
	*silent = &shown->addCheckbox("Do not ask again for notes, steps and points");
	ui.present(std::move(shown));
}

std::function<void(bool, const juce::String &, const juce::String &, Deletion::Then)> Deletion::asking(UiContext &ui, juce::Component &owner)
{
	return [&ui, &owner](bool detail, const juce::String &title, const juce::String &message, Then then)
	{
		if (detail)
			askDetail(ui, owner, title, message + UNDO, std::move(then));
		else
			ask(ui, owner, title, message + UNDO, std::move(then));
	};
}
