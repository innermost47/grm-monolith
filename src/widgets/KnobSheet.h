// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "ModuleControlWatcher.h"
#include "ParamKnob.h"
#include "ParamMenu.h"
#include "ParamSwitch.h"
#include "pages/ModulePage.h"

// Every knob of a module that is heard, by section, with its value when there is room.
class KnobSheet final : public ModulePage
{
public:
	KnobSheet(UiContext &context, ModuleControlWatcher &watcher, int module);

	void refresh() override;
	void paint(juce::Graphics &g) override;
	void resized() override;

private:
	struct Section
	{
		juce::String title;
		std::vector<std::unique_ptr<ParamControl>> controls;
		std::vector<std::string> suffixes;
		int top = 0;
		bool shown = true;
	};
	int columnsIn(int width) const;
	void count(int columns, int &rows, int &titles) const;
	void flow(juce::Rectangle<int> area); // one after the other, without titles, when the sheet is short
	bool titled = true;
	bool belongs(const Section &section) const;

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	const juce::String prefix;
	std::vector<Section> sections;
	ParamMenu strands;
};
