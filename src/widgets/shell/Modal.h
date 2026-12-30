// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <vector>
#include "models/window/ui.hpp"
#include "widgets/shell/EquationsPanel.h"

// A dialog inside the plugin's window, in the style of the GRM family: it darkens the window, shows the GRM's
// equations on its left, a title, a message, rows (a link, a checkbox) and buttons. Escape or a button closes it
// (it hides) and calls onDismiss once; its owner frees it later, never from onDismiss (the click still runs).
class Modal : public juce::Component
{
public:
	explicit Modal(const juce::String &titleText);

	void setMessage(const juce::String &text);
	// Rows under the message, from the top (the dialog owns them).
	juce::HyperlinkButton &addLink(const juce::String &text, const juce::URL &url);
	juce::ToggleButton &addCheckbox(const juce::String &text);
	// A text to type, focused when the dialog shows: Return clicks the first button, Escape closes the dialog.
	juce::TextEditor &addTextField(const juce::String &text);
	// A button of the bottom row, from left to right: onClick runs, then the dialog closes.
	// A question: `button` does it, "Cancel" does not.
	static std::unique_ptr<Modal> choice(const juce::String &title, const juce::String &message, const juce::String &button, std::function<void()> then);
	juce::TextButton &addButton(const juce::String &text, std::function<void()> onClick = nullptr);
	// Covers `parent` and takes the keyboard.
	void show(juce::Component &parent);
	void dismiss();

	std::function<void()> onDismiss;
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
	std::vector<std::unique_ptr<juce::Component>> rows;
	std::vector<std::unique_ptr<juce::TextButton>> buttons;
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
