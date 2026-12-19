// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "Modal.h"
#include <algorithm>
#include <cmath>

Modal::Modal(const juce::String &titleText)
{
	setWantsKeyboardFocus(true);
	addAndMakeVisible(side);
	title.setText(titleText, juce::dontSendNotification);
	title.setFont(juce::FontOptions(typography.xxl, juce::Font::bold));
	title.setColour(juce::Label::textColourId, juce::Colour(palette.warmWhite));
	addAndMakeVisible(title);
	message.setFont(juce::FontOptions(typography.regular));
	message.setColour(juce::Label::textColourId, juce::Colour(palette.mediumGrey));
	message.setJustificationType(juce::Justification::topLeft);
	addAndMakeVisible(message);
}

void Modal::setContent(std::unique_ptr<juce::Component> editor, int width, int height)
{
	dimensions.modalWidth = width;
	dimensions.modalMinHeight = dimensions.modalMaxHeight = height;
	contentEditor = std::move(editor);
	addAndMakeVisible(*contentEditor);
	message.setVisible(false);
	resized();
}

void Modal::setMessage(const juce::String &text)
{
	message.setText(text, juce::dontSendNotification);
	resized();
}

juce::HyperlinkButton &Modal::addLink(const juce::String &text, const juce::URL &url)
{
	auto &link = addRow(std::make_unique<juce::HyperlinkButton>(text, url));
	link.setFont(juce::FontOptions(typography.regular, juce::Font::bold), false, juce::Justification::centredLeft);
	link.setColour(juce::HyperlinkButton::textColourId, juce::Colour(palette.terracotta));
	link.setTooltip(url.toString(false));
	return link;
}

juce::ToggleButton &Modal::addCheckbox(const juce::String &text)
{
	return addRow(std::make_unique<juce::ToggleButton>(text));
}

juce::TextEditor &Modal::addTextField(const juce::String &text)
{
	auto &editor = addRow(std::make_unique<juce::TextEditor>());
	editor.setFont(juce::FontOptions(typography.regular));
	editor.setColour(juce::TextEditor::backgroundColourId, juce::Colour(palette.charcoal));
	editor.setColour(juce::TextEditor::textColourId, juce::Colour(palette.warmWhite));
	editor.setColour(juce::TextEditor::outlineColourId, juce::Colour(palette.darkGrey));
	editor.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colour(palette.terracotta));
	editor.setText(text, false);
	editor.onReturnKey = [this]
	{
		if (!buttons.empty())
			buttons.front()->triggerClick();
	};
	editor.onEscapeKey = [this]
	{ dismiss(); };
	field = &editor;
	return editor;
}

juce::TextButton &Modal::addButton(const juce::String &text, std::function<void()> onClick)
{
	auto button = std::make_unique<juce::TextButton>(text);
	button->onClick = [this, onClick = std::move(onClick)]
	{
		if (onClick)
			onClick();
		dismiss();
	};
	auto &added = *button;
	addAndMakeVisible(added);
	buttons.push_back(std::move(button));
	resized();
	return added;
}

void Modal::show(juce::Component &parent)
{
	parent.addAndMakeVisible(this);
	setBounds(parent.getLocalBounds());
	toFront(true);
	if (field != nullptr)
	{
		field->grabKeyboardFocus();
		field->selectAll();
	}
	else
		grabKeyboardFocus();
}

void Modal::dismiss()
{
	if (dismissed)
		return;
	dismissed = true;
	setVisible(false);
	if (onDismiss)
		onDismiss();
}

bool Modal::keyPressed(const juce::KeyPress &key)
{
	if (key == juce::KeyPress::escapeKey)
		dismiss();
	return true; // a dialog keeps the keys from the window behind it
}

int Modal::messageHeight(int width)
{
	if (message.getText().isEmpty() || width <= 0)
		return 0;
	// The theme computes the line count from the inner label height.
	// Measure the same usable width and reserve complete lines plus borders.
	const auto border = message.getLookAndFeel().getLabelBorderSize(message);
	juce::AttributedString text;
	text.append(message.getText(), message.getFont());
	juce::TextLayout layout;
	layout.createLayout(text, static_cast<float>(std::max(1, width - border.getLeftAndRight())));
	const float lines = layout.getNumLines() * message.getFont().getHeight();
	return border.getTopAndBottom() + static_cast<int>(std::ceil(std::max(layout.getHeight(), lines)));
}

// As wide as the family's dialog, as tall as its content needs (title, message, rows, buttons).
juce::Rectangle<int> Modal::panelBounds()
{
	const auto &d = dimensions;
	const int width = std::min(d.modalWidth, getWidth());
	const int body = width - d.modalSide - 2 * d.modalPadding;
	const int content = 2 * d.modalPadding + d.modalTitle + messageHeight(body) + spacing.lg +
						static_cast<int>(rows.size()) * d.modalRow + spacing.xl + d.buttonHeight;
	const int height = std::min(std::clamp(content, d.modalMinHeight, d.modalMaxHeight), getHeight());
	return getLocalBounds().withSizeKeepingCentre(width, height);
}

void Modal::paint(juce::Graphics &g)
{
	g.fillAll(juce::Colour(palette.obsidian).withAlpha(opacity.alpha08));
	const auto panel = panelBounds().toFloat();
	g.setColour(juce::Colour(palette.charcoalDark));
	g.fillRoundedRectangle(panel, borders.modalCorner);
	g.setColour(juce::Colour(palette.darkGrey));
	g.drawRoundedRectangle(panel, borders.modalCorner, borders.base);
	const float divider = panel.getX() + static_cast<float>(dimensions.modalSide);
	g.drawVerticalLine(static_cast<int>(divider), panel.getY() + static_cast<float>(spacing.xl),
					   panel.getBottom() - static_cast<float>(spacing.xl));
}

void Modal::resized()
{
	const auto &d = dimensions;
	auto panel = panelBounds();
	side.setBounds(panel.removeFromLeft(d.modalSide));
	auto body = panel.reduced(d.modalPadding);
	title.setBounds(body.removeFromTop(d.modalTitle));

	auto buttonRow = body.removeFromBottom(d.buttonHeight);
	for (auto it = buttons.rbegin(); it != buttons.rend(); ++it)
	{
		(*it)->setBounds(buttonRow.removeFromRight(d.modalButtonWidth));
		buttonRow.removeFromRight(spacing.lg);
	}
	body.removeFromBottom(spacing.xl);
	for (auto it = rows.rbegin(); it != rows.rend(); ++it)
		(*it)->setBounds(body.removeFromBottom(d.modalRow));
	if (contentEditor)
		contentEditor->setBounds(body.withTrimmedTop(spacing.lg));
	else
	{
		body.removeFromBottom(spacing.lg);
		message.setBounds(body);
	}
}
