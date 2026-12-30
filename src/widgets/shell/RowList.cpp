// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/shell/RowList.h"
#include "models/window/ui.hpp"
#include "style/TextWidth.h"

namespace { constexpr int HEIGHT = 30, SIDE = 12; constexpr float MARK = 6.0f; }

RowList::RowList(const juce::String &name)
{
	setName(name);
	list.setModel(this);
	list.setRowHeight(HEIGHT);
	list.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
	list.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
	list.setWantsKeyboardFocus(false); // whoever holds it hears the keys
	addAndMakeVisible(list);
}

void RowList::setRows(std::vector<Row> wanted)
{
	rows = std::move(wanted);
	lighted = -1;
	list.updateContent();
	list.repaint();
}

void RowList::light(int row)
{
	lighted = row;
	if (row >= 0)
		list.scrollToEnsureRowIsOnscreen(row);
	list.repaint();
}

void RowList::step(int way)
{
	if (rows.empty())
		return;
	light(juce::jlimit(0, static_cast<int>(rows.size()) - 1, lighted < 0 ? (way > 0 ? 0 : static_cast<int>(rows.size()) - 1) : lighted + way));
	if (onPick)
		onPick(lighted);
}

void RowList::paintListBoxItem(int index, juce::Graphics &g, int width, int height, bool)
{
	if (!juce::isPositiveAndBelow(index, static_cast<int>(rows.size())))
		return;
	const auto &p = ui::palette();
	const auto &row = rows[static_cast<std::size_t>(index)];
	auto area = juce::Rectangle<int>(width, height).reduced(2, 1);
	const bool lit = index == lighted;
	if (lit)
	{
		g.setColour(juce::Colour(p.gold));
		g.fillRoundedRectangle(area.toFloat(), 10.0f);
	}
	area.reduce(SIDE, 0);
	if (row.marked)
	{
		g.setColour(juce::Colour(lit ? p.obsidian : p.gold));
		g.fillEllipse(area.removeFromLeft(static_cast<int>(MARK) + 6).toFloat().withSizeKeepingCentre(MARK, MARK).translated(-3.0f, 0.0f));
	}
	const juce::Font small{juce::FontOptions(ui::Typography{}.info)};
	g.setFont(small);
	g.setColour(juce::Colour(lit ? p.obsidian : row.titled ? p.warmWhite : p.mediumGrey));
	const int note = juce::jmin(area.getWidth() / 2, ui::textWidth(small, row.note));
	g.drawText(row.note, area.removeFromRight(note), juce::Justification::centredRight);
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(lit ? p.obsidian : p.warmWhite));
	g.drawFittedText(row.text, area.withTrimmedRight(6), juce::Justification::centredLeft, 1, 0.8f);
}

void RowList::listBoxItemClicked(int row, const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu())
	{
		if (onMenu)
			onMenu(row);
		return;
	}
	light(row);
	if (onPick)
		onPick(row);
}

void RowList::listBoxItemDoubleClicked(int row, const juce::MouseEvent &)
{
	if (onConfirm)
		onConfirm(row);
}

juce::String RowList::getTooltipForRow(int row) { return juce::isPositiveAndBelow(row, static_cast<int>(rows.size())) && rows[static_cast<std::size_t>(row)].marked ? "Right-click: rename, move or delete it" : juce::String(); }
