// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include "models/recording/TakeEntry.hpp"
#include "widgets/shell/IconButton.h"

// One take of the list: play it, its name, how long it lasts, delete it. A double click on it renames it.
class TakeRow final : public juce::Component
{
public:
	TakeRow();

	void show(int index, const instrument::TakeEntry &take, const juce::String &told, bool chosen, bool playing);
	void rename(); // opens its name for writing
	bool isRenamed() const { return name.isBeingEdited(); }
	const juce::File &file() const { return entry.file; }

	std::function<void(int row)> onChoose, onPlay, onDelete, onMenu;
	std::function<void(int row, const juce::String &name)> onName;

	void paint(juce::Graphics &g) override;
	void resized() override;
	void mouseDown(const juce::MouseEvent &e) override;
	void mouseDoubleClick(const juce::MouseEvent &e) override;

private:
	int row = -1;
	instrument::TakeEntry entry;
	bool lit = false, sounding = false;
	juce::Label name;
	IconButton play{ui::IconId::play, "Listen to this take"}, stop{ui::IconId::stop, "Stop this take"}, bin{ui::IconId::trash, "Delete this take"};
};
