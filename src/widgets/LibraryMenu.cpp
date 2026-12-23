// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "LibraryMenu.h"

LibraryMenu::LibraryMenu(UiContext &context, juce::Component &from, const instrument::PresetLibrary &files, const juce::String &what, const juce::String &of)
	: ui(context), owner(from), library(files), thing(what), whose(of) {}

std::function<void()> LibraryMenu::line(std::function<void(const LibraryMenu &)> action) const
{
	return [this, alive = juce::Component::SafePointer<juce::Component>(&owner), action = std::move(action)]
	{
		if (alive != nullptr)
			action(*this);
	};
}

void LibraryMenu::addTo(juce::PopupMenu &menu) const
{
	menu.addItem("Save this " + thing + "...", line([](const LibraryMenu &m) { m.save(); }));
	const auto mine = library.names();
	if (mine.isEmpty())
		return;
	juce::PopupMenu deletion;
	for (const auto &name : mine)
		deletion.addItem(name, line([name](const LibraryMenu &m) { m.remove(name); }));
	menu.addSubMenu("Delete", deletion);
	menu.addSectionHeader("Yours");
	for (const auto &name : mine)
	{
		juce::PopupMenu::Item item(name);
		item.action = line([name](const LibraryMenu &m) { m.take(name); });
		if (dress)
			dress(item, name);
		menu.addItem(std::move(item));
	}
}

void LibraryMenu::take(const juce::String &name) const
{
	if (!onTake(name))
		tell("The " + thing + " \"" + name + "\" could not be read.");
}

void LibraryMenu::save() const
{
	auto shown = std::make_unique<Modal>("Save the " + thing + " of " + whose);
	shown->setMessage("Name of the " + thing + ". A " + thing + " of the same name is replaced.");
	auto &field = shown->addTextField(called ? called() : juce::String());
	shown->addButton("Save", line([&field](const LibraryMenu &m)
	{
		const auto name = field.getText();
		if (instrument::PresetLibrary::legalName(name).isEmpty())
			return;
		if (!m.onSave(name))
			m.tell("The " + m.thing + " could not be saved under \"" + name + "\".");
		if (m.onChange)
			m.onChange();
	}));
	shown->addButton("Cancel");
	ui.present(std::move(shown));
}

void LibraryMenu::remove(const juce::String &name) const
{
	auto shown = std::make_unique<Modal>("Delete a " + thing);
	shown->setMessage("Delete \"" + name + "\"? It goes to the trash; the modules keep the " + thing + " they have.");
	shown->addButton("Delete", line([name](const LibraryMenu &m)
	{
		if (!m.library.remove(name))
			m.tell("The " + m.thing + " \"" + name + "\" could not be deleted.");
		if (m.onChange)
			m.onChange();
	}));
	shown->addButton("Cancel");
	ui.present(std::move(shown));
}

void LibraryMenu::tell(const juce::String &message) const
{
	auto shown = std::make_unique<Modal>(thing.substring(0, 1).toUpperCase() + thing.substring(1) + "s");
	shown->setMessage(message);
	shown->addButton("OK");
	ui.present(std::move(shown));
}
