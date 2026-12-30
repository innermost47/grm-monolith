// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <vector>
#include "widgets/recording/TakeRow.h"

// The takes, the latest first. F2 renames the one that is chosen, Return plays it, Delete asks and deletes it.
class TakeList final : public juce::Component, private juce::ListBoxModel
{
public:
	TakeList();
	~TakeList() override;

	void show(std::vector<instrument::TakeEntry> takes, const juce::String &project);
	void playing(const juce::File &take); // none at rest
	juce::File chosen() const;
	void choose(const juce::File &take);
	bool isRenaming() const;
	int count() const { return static_cast<int>(entries.size()); }

	std::function<void(const juce::File &)> onPlay, onOpen, onDelete, onMenu;
	std::function<void(const juce::File &, const juce::String &name)> onName;
	void rename(const juce::File &take);

	void resized() override { list.setBounds(getLocalBounds()); }
	bool keyPressed(const juce::KeyPress &key) override;

private:
	int getNumRows() override { return count(); }
	void paintListBoxItem(int, juce::Graphics &, int, int, bool) override {}
	juce::Component *refreshComponentForRow(int row, bool selected, juce::Component *existing) override;
	void selectedRowsChanged(int row) override;
	void deleteKeyPressed(int row) override { on(row, onDelete); }
	void returnKeyPressed(int row) override { on(row, onPlay); }
	juce::String getNameForRow(int row) override;
	void on(int row, const std::function<void(const juce::File &)> &what);

	std::vector<instrument::TakeEntry> entries;
	juce::String project;
	juce::File heard, picked;
	juce::ListBox list;
};
