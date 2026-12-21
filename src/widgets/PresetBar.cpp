// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PresetBar.h"

namespace
{
	enum MenuItem
	{
		SAVE = 1,
		SAVE_AS,
		RENAME,
		DELETE_PRESET
	};

	juce::String quoted(const juce::String &name)
	{
		return "\"" + name + "\"";
	}
}

PresetBar::PresetBar(instrument::PresetManager &manager, instrument::EditHistory &history, bool standalone, DialogPresenter present)
	: presets(manager), edits(history), presentDialog(std::move(present)), showEdits(standalone)
{
	selector.setComponentID("presetSelector");
	selector.onChange = [this]
	{ choose(); };
	addAndMakeVisible(selector);

	saveButton.onClick = [this]
	{ showMenu(); };
	addAndMakeVisible(saveButton);

	refresh();
	vblankAttachment = juce::VBlankAttachment(this, [this](double)
											  {
		if (presets.currentProgram() != shownProgram || presets.programCount() != shownCount || (showEdits && presets.isDirty() != shownDirty))
			refresh(); });
}

void PresetBar::refresh()
{
	shownProgram = presets.currentProgram();
	const auto names = presets.userPresetNames();
	const auto &factory = presets.factoryNames();
	shownCount = names.size() + factory.size() + 1;
	shownDirty = showEdits && presets.isDirty();
	selector.setTextWhenNothingSelected(shownDirty ? "Presets *" : "Presets");
	selector.clear(juce::dontSendNotification);
	auto add = [&](int program, juce::String label)
	{
		if (shownDirty && program == shownProgram)
			label += " *";
		selector.addItem(label, program + 1);
	};
	add(0, instrument::PresetManager::INIT_NAME);
	selector.addSeparator();
	for (int i = 0; i < factory.size(); ++i)
		add(1 + names.size() + i, factory[i]);
	if (!names.isEmpty())
		selector.addSeparator();
	for (int i = 0; i < names.size(); ++i)
		add(1 + i, names[i]);
	selector.setSelectedId(presets.currentProgram() + 1, juce::dontSendNotification);
}

void PresetBar::choose()
{
	const int id = selector.getSelectedId();
	if (id > 0)
		edits.choosePreset(id - 1);
}

void PresetBar::showMenu()
{
	const bool user = presets.isUserPreset();
	const auto name = quoted(presets.currentName());
	juce::PopupMenu menu;
	menu.addItem(SAVE, user ? "Save " + name : juce::String("Save"), user);
	menu.addItem(SAVE_AS, "Save as...");
	menu.addSeparator();
	menu.addItem(RENAME, user ? "Rename " + name + "..." : juce::String("Rename..."), user);
	menu.addItem(DELETE_PRESET, user ? "Delete " + name + "..." : juce::String("Delete..."), user);

	// Under the whole bar, as wide as it: the button sits at the window's right edge.
	const auto bar = selector.getBounds().getUnion(saveButton.getBounds());
	menu.showMenuAsync(juce::PopupMenu::Options()
						   .withTargetComponent(this)
						   .withTargetScreenArea(localAreaToGlobal(bar))
						   .withMinimumWidth(bar.getWidth()),
					   [safe = juce::Component::SafePointer<PresetBar>(this)](int result)
					   {
						   if (safe == nullptr)
							   return;
						   switch (result)
						   {
						   case SAVE:
							   safe->saveReplacing(safe->presets.currentName());
							   break;
						   case SAVE_AS:
							   safe->saveAs();
							   break;
						   case RENAME:
							   safe->renameCurrent();
							   break;
						   case DELETE_PRESET:
							   safe->deleteCurrent();
							   break;
						   default:
							   break;
						   }
					   });
}

void PresetBar::saveShortcut()
{
	if (presets.isDirty() && presets.isUserPreset() && presets.hasUserPreset(presets.currentName()))
		saveReplacing(presets.currentName());
	else
		saveAs();
}

void PresetBar::requestClose(std::function<void()> finish)
{
	if (!presets.isDirty())
	{
		finish();
		return;
	}

	const auto name = presets.currentName();
	const bool unnamed = name.isEmpty();
	auto shown = std::make_unique<Modal>("Unsaved changes");
	shown->setMessage(unnamed ? "Save this sound as a preset before closing?" :
		"Save changes to " + quoted(name) + " before closing? Discard restores the original sound.");
	shown->addButton(presets.isUserPreset() ? "Save" : "Save as...", [this, finish]
	{
		if (presets.isUserPreset())
			saveReplacing(presets.currentName(), finish);
		else
			saveAs(finish);
	});
	shown->addButton(unnamed ? "Keep sound" : "Discard", [this, finish, unnamed]
	{
		if (unnamed || presets.discardChanges())
			finish();
		else
			tell("Restore preset", "The original preset could not be loaded. The current sound has been kept.");
	});
	shown->addButton("Cancel");
	presentDialog(std::move(shown));
}

void PresetBar::saveAs(std::function<void()> afterSave)
{
	askName("Save preset", "Save", presets.isUserPreset() ? presets.currentName() : juce::String(), [this, afterSave](const juce::String &name)
			{
		const bool replacesAnother = presets.hasUserPreset(name) &&
									 instrument::PresetLibrary::legalName(name) != presets.currentName();
		if (!replacesAnother)
		{
			saveReplacing(name, afterSave);
			return;
		}
		confirm("Replace preset", "A preset named " + quoted(instrument::PresetLibrary::legalName(name)) +
									  " already exists. Replace it with the current sound?",
				"Replace", [this, name, afterSave]
				{ saveReplacing(name, afterSave); }); });
}

void PresetBar::saveReplacing(const juce::String &name, const std::function<void()> &afterSave)
{
	if (presets.saveUser(name))
	{
		refresh();
		if (afterSave)
			afterSave();
	}
	else
		tell("Save preset", "The preset could not be saved under " + quoted(name) + ".");
}

void PresetBar::renameCurrent()
{
	askName("Rename preset", "Rename", presets.currentName(), [this](const juce::String &name)
			{
		if (presets.renameCurrent(name))
			refresh();
		else if (presets.hasUserPreset(name))
			tell("Rename preset", "A preset named " + quoted(instrument::PresetLibrary::legalName(name)) + " already exists.");
		else
			tell("Rename preset", "The preset could not be renamed " + quoted(name) + "."); });
}

void PresetBar::deleteCurrent()
{
	confirm("Delete preset", "Delete the preset " + quoted(presets.currentName()) +
								 "? It goes to the trash; the current sound stays as it is.",
			"Delete", [this]
			{
		if (presets.removeCurrent())
			refresh();
		else
			tell("Delete preset", "The preset could not be deleted."); });
}

void PresetBar::askName(const juce::String &title, const juce::String &button, const juce::String &initial,
						std::function<void(const juce::String &)> then)
{
	auto shown = std::make_unique<Modal>(title);
	shown->setMessage("Name of the preset:");
	auto &field = shown->addTextField(initial);
	shown->addButton(button, [&field, then = std::move(then)]
					 {
		const auto name = field.getText();
		if (instrument::PresetLibrary::legalName(name).isNotEmpty())
			then(name); });
	shown->addButton("Cancel");
	presentDialog(std::move(shown));
}

void PresetBar::confirm(const juce::String &title, const juce::String &message, const juce::String &button, std::function<void()> then)
{
	auto shown = std::make_unique<Modal>(title);
	shown->setMessage(message);
	shown->addButton(button, std::move(then));
	shown->addButton("Cancel");
	presentDialog(std::move(shown));
}

void PresetBar::tell(const juce::String &title, const juce::String &message)
{
	auto shown = std::make_unique<Modal>(title);
	shown->setMessage(message);
	shown->addButton("OK");
	presentDialog(std::move(shown));
}

void PresetBar::resized()
{
	auto area = getLocalBounds().reduced(GAP, 4);
	saveButton.setBounds(area.removeFromRight(ui::HEADER_BUTTON_SIZE).withSizeKeepingCentre(ui::HEADER_BUTTON_SIZE, ui::HEADER_BUTTON_SIZE));
	area.removeFromRight(GAP);
	selector.setBounds(area.removeFromRight(SELECTOR_WIDTH));
}
