// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "PresetBar.h"

PresetBar::PresetBar(instrument::PresetManager &manager) : presets(manager)
{
	selector.setTextWhenNothingSelected("Presets");
	selector.onChange = [this]
	{ choose(); };
	addAndMakeVisible(selector);

	saveButton.onClick = [this]
	{ askNameAndSave(); };
	addAndMakeVisible(saveButton);

	refresh();
}

void PresetBar::refresh()
{
	selector.clear(juce::dontSendNotification);
	juce::String category;
	for (int i = 0; i < presets.factoryCount(); ++i)
	{
		if (presets.factoryCategory(i) != category)
		{
			category = presets.factoryCategory(i);
			selector.addSectionHeading(category);
		}
		selector.addItem(presets.factoryName(i), i + 1);
	}

	const auto userNames = presets.userPresetNames();
	if (!userNames.isEmpty())
	{
		selector.addSectionHeading("User");
		for (int i = 0; i < userNames.size(); ++i)
			selector.addItem(userNames[i], USER_ID_OFFSET + i);
	}
	selector.setSelectedId(presets.currentFactory() + 1, juce::dontSendNotification);
}

void PresetBar::choose()
{
	const int id = selector.getSelectedId();
	if (id >= USER_ID_OFFSET)
		presets.loadUser(selector.getText());
	else if (id > 0)
		presets.applyFactory(id - 1);
}

void PresetBar::askNameAndSave()
{
	saveDialog = std::make_unique<juce::AlertWindow>("Save preset", "Name of the preset:", juce::MessageBoxIconType::NoIcon);
	saveDialog->addTextEditor("name", selector.getText());
	saveDialog->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
	saveDialog->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
	saveDialog->enterModalState(true, juce::ModalCallbackFunction::create([this](int result)
																	  {
		if (result == 1 && saveDialog != nullptr && presets.saveUser(saveDialog->getTextEditorContents("name")))
			refresh();
		saveDialog.reset(); }));
}

void PresetBar::resized()
{
	auto area = getLocalBounds().reduced(6, 4);
	saveButton.setBounds(area.removeFromRight(70));
	area.removeFromRight(6);
	selector.setBounds(area.removeFromRight(260));
}

void PresetBar::paint(juce::Graphics &g)
{
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRoundedRectangle(getLocalBounds().toFloat(), 4.0f);
	g.setColour(juce::Colour(palette.warmWhite));
	g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
	g.drawText("GRM MONOLITH", getLocalBounds().reduced(10, 0), juce::Justification::centredLeft);
}
