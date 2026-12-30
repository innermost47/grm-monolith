// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/recording/TakeList.h"
#include <algorithm>
#include "core/recording/TakeNames.h"
#include "widgets/recording/TakeClock.h"

namespace { constexpr int ROW = 32; }

TakeList::TakeList()
{
	setName("Takes");
	list.setModel(this);
	list.setRowHeight(ROW);
	list.setTitle("Takes");
	list.setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
	list.setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
	addAndMakeVisible(list);
}

TakeList::~TakeList() { list.setModel(nullptr); }

void TakeList::show(std::vector<instrument::TakeEntry> takes, const juce::String &of)
{
	if (isRenaming()) // what is being written stays under the hand
		return;
	entries = std::move(takes);
	project = of;
	list.updateContent();
	choose(picked);
}

void TakeList::playing(const juce::File &take)
{
	if (take == heard)
		return;
	heard = take;
	if (!isRenaming())
		list.updateContent();
}

juce::File TakeList::chosen() const
{
	const int row = list.getSelectedRow();
	return juce::isPositiveAndBelow(row, count()) ? entries[static_cast<std::size_t>(row)].file : juce::File();
}

void TakeList::choose(const juce::File &take)
{
	picked = take; // it may only come with the next list
	const auto found = std::find_if(entries.begin(), entries.end(), [&](const auto &one) { return one.file == take; });
	if (found == entries.end())
		list.deselectAllRows();
	else
		list.selectRow(static_cast<int>(found - entries.begin()));
	list.updateContent();
}

bool TakeList::isRenaming() const
{
	for (int row = 0; row < count(); ++row)
		if (const auto *one = dynamic_cast<TakeRow *>(list.getComponentForRowNumber(row)); one != nullptr && one->isRenamed())
			return true;
	return false;
}

void TakeList::rename(const juce::File &take)
{
	choose(take);
	if (auto *one = dynamic_cast<TakeRow *>(list.getComponentForRowNumber(list.getSelectedRow())))
		one->rename();
}

bool TakeList::keyPressed(const juce::KeyPress &key)
{
	if (!key.isKeyCode(juce::KeyPress::F2Key) || chosen() == juce::File())
		return false;
	rename(chosen());
	return true;
}

void TakeList::on(int row, const std::function<void(const juce::File &)> &what)
{
	if (juce::isPositiveAndBelow(row, count()))
		what(juce::File(entries[static_cast<std::size_t>(row)].file)); // a copy: the list may change under it
}

void TakeList::selectedRowsChanged(int row)
{
	if (juce::isPositiveAndBelow(row, count()))
		picked = entries[static_cast<std::size_t>(row)].file;
	list.updateContent();
}

juce::String TakeList::getNameForRow(int row)
{
	if (!juce::isPositiveAndBelow(row, count()))
		return {};
	const auto &one = entries[static_cast<std::size_t>(row)];
	return one.file.getFileNameWithoutExtension() + ", " + ui::takeClock(one.seconds);
}

juce::Component *TakeList::refreshComponentForRow(int row, bool selected, juce::Component *existing)
{
	std::unique_ptr<juce::Component> held(existing);
	if (!juce::isPositiveAndBelow(row, count()))
		return nullptr;
	if (held == nullptr)
	{
		auto made = std::make_unique<TakeRow>();
		made->onChoose = [this](int at)
		{
			list.selectRow(at);
			list.grabKeyboardFocus();
		};
		made->onOpen = [this](int at) { on(at, onOpen); };
		made->onPlay = [this](int at) { on(at, onPlay); };
		made->onDelete = [this](int at) { on(at, onDelete); };
		made->onMenu = [this](int at) { on(at, onMenu); };
		made->onName = [this](int at, const juce::String &name)
		{
			if (juce::isPositiveAndBelow(at, count()))
				onName(juce::File(entries[static_cast<std::size_t>(at)].file), name);
		};
		held = std::move(made);
	}
	const auto &one = entries[static_cast<std::size_t>(row)];
	static_cast<TakeRow *>(held.get())->show(row, one, instrument::TakeNames::told(one.file, project, juce::Time::getCurrentTime()), selected, one.file == heard);
	return held.release();
}
