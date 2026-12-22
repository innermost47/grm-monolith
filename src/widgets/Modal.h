// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "../models/ui.hpp"
#include "EquationsPanel.h"

// A dialog inside the plugin's window, in the style of the GRM family: it darkens the window, shows the GRM's
// equations on its left, a title, a message, rows (a link, a checkbox) and buttons. Escape or a button closes it
// (it hides) and calls onDismiss once; its owner frees it later, never from onDismiss (the click still runs).
class Modal : public juce::Component
{
public:
	explicit Modal(const juce::String &titleText);

	void setMessage(const juce::String &text);
	// A full editor replaces the message area while retaining the side art,
	// title, action row, keyboard handling and close semantics.
	void setContent(std::unique_ptr<juce::Component> editor, int width, int height);
	// Rows under the message, from the top (the dialog owns them).
	juce::HyperlinkButton &addLink(const juce::String &text, const juce::URL &url);
	juce::ToggleButton &addCheckbox(const juce::String &text);
	juce::ToggleButton &addParameterSwitch(juce::AudioProcessorValueTreeState &state, const juce::String &id, const juce::String &text)
	{
		auto &toggle = addCheckbox(text);
		switches.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(state, id, toggle));
		return toggle;
	}
	juce::ComboBox &addParameterMenu(juce::AudioProcessorValueTreeState &state, const juce::String &id)
	{
		auto &menu = addRow(std::make_unique<juce::ComboBox>());
		auto *parameter = state.getParameter(id);
		menu.setName(parameter->getName(128));
		menu.addItemList(parameter->getAllValueStrings(), 1);
		menus.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(state, id, menu));
		return menu;
	}
	void addControl(std::unique_ptr<juce::Component> control) { addRow(std::move(control)); }
	// A text to type, focused when the dialog shows: Return clicks the first button, Escape closes the dialog.
	juce::TextEditor &addTextField(const juce::String &text);
	// A button of the bottom row, from left to right: onClick runs, then the dialog closes.
	juce::TextButton &addButton(const juce::String &text, std::function<void()> onClick = nullptr);
	void enableForChoice(juce::Button &button, juce::RangedAudioParameter &choice, int index) { enableForChoices(button, choice, {index}); }
	void enableForChoices(juce::Button &button, juce::RangedAudioParameter &choice, std::vector<int> indices)
	{
		conditions.push_back(std::make_unique<juce::ParameterAttachment>(choice, [&button, indices = std::move(indices)](float value)
			{ button.setEnabled(std::find(indices.begin(), indices.end(), juce::roundToInt(value)) != indices.end()); }));
		conditions.back()->sendInitialUpdate();
	}

	// Covers `parent` and takes the keyboard.
	void show(juce::Component &parent);
	void dismiss();

	std::function<void()> onDismiss;
	bool staysOverDesk = false; // it holds nothing of the desk under it, which may be built again
	bool isDismissed() const { return dismissed; }

	void paint(juce::Graphics &g) override;
	void resized() override;
	bool keyPressed(const juce::KeyPress &key) override;

private:
	juce::Rectangle<int> panelBounds();
	int messageHeight(int width);
	template <class Row>
	Row &addRow(std::unique_ptr<Row> row)
	{
		auto &added = *row;
		addAndMakeVisible(added);
		rows.push_back(std::move(row));
		resized();
		return added;
	}

	EquationsPanel side;
	juce::Label title, message;
	std::unique_ptr<juce::Component> contentEditor;
	std::vector<std::unique_ptr<juce::Component>> rows;
	std::vector<std::unique_ptr<juce::TextButton>> buttons;
	std::vector<std::unique_ptr<juce::ParameterAttachment>> conditions;
	std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> switches;
	std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>> menus;
	juce::TextEditor *field = nullptr;
	bool dismissed = false;
	const ui::Palette &palette = ui::palette();
	ui::Typography typography;
	ui::Spacing spacing;
	ui::Borders borders;
	ui::Opacity opacity;
	ui::Dimensions dimensions;

	JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Modal)
};
