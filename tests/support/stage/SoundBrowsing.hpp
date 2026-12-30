// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <algorithm>
#include "support/stage/EditorHarness.hpp"
#include "widgets/modules/SoundBrowser.h"

namespace grmtest::editor
{
	inline bool showsRow(SoundBrowser &browser, const juce::String &listName, const juce::String &expected, bool personal = false)
	{
		auto *rows = named<RowList>(browser, listName);
		auto *list = rows ? findVisible<juce::ListBox>(*rows, [](const auto &) { return true; }) : nullptr;
		if (!list || rows->lit() < 0)
			return list && expected.isEmpty();
		const auto &row = rows->getRows().at(static_cast<std::size_t>(rows->lit()));
		return row.text == expected && row.marked == personal && list->getLocalBounds().contains(list->getRowPosition(rows->lit(), true).getCentre());
	}

	inline bool showsSound(SoundBrowser &browser, const juce::String &expected, bool personal = false)
	{
		return showsRow(browser, "Sounds", expected, personal);
	}

	inline SoundBrowser *openBrowser(GrmMonolithPluginEditor &editor, juce::Button *opener)
	{
		if (opener == nullptr)
			return nullptr;
		opener->onClick();
		return findVisible<SoundBrowser>(editor, [](const auto &) { return true; });
	}

	// The line of `list` that reads `text`, as a click takes it; false when there is none.
	inline bool pickLine(GrmMonolithPluginEditor &editor, RowList *list, const juce::String &text)
	{
		if (list == nullptr)
			return false;
		const auto &rows = list->getRows();
		const auto found = std::find_if(rows.begin(), rows.end(), [&](const auto &row) { return row.text == text; });
		if (found == rows.end())
			return false;
		const int row = static_cast<int>(found - rows.begin());
		list->light(row);
		list->onPick(row);
		frames(editor);
		return true;
	}

	// Through the browser `opener` opens, which must stay until it is done with.
	inline bool takeSound(GrmMonolithPluginEditor &editor, juce::Button *opener, const juce::String &name)
	{
		auto *browser = openBrowser(editor, opener);
		if (browser == nullptr || !pickLine(editor, named<RowList>(*browser, "Categories"), SoundBrowser::ALL)
			|| !pickLine(editor, named<RowList>(*browser, "Sounds"), name))
			return false;
		if (findVisible<SoundBrowser>(editor, [](const auto &) { return true; }) != browser)
			return false;
		browser->onDone();
		return true;
	}
}
