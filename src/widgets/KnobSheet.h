// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "ModuleControlWatcher.h"
#include "ParamKnob.h"
#include "ParamMenu.h"
#include "SwitchRow.h"
#include "pages/ModulePage.h"

// Every knob of a module that is heard, by section, with its value when there is room. The switches of a section stand
// together under its knobs.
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

		std::vector<ParamControl *> knobs() const; // in sight
		SwitchRow::Switches switches() const;	   // too
	};
	int columnsIn(int width) const;
	// Rows of knobs, and the px that have no choice: titles and switches.
	void count(int columns, int width, int &rows, int &titles, int &fixed) const;
	static void lay(const std::vector<juce::Component *> &cells, juce::Rectangle<int> area, int columns, int row);
	void flow(juce::Rectangle<int> area); // one after the other, without titles, when the sheet is short
	bool titled = true;

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	const juce::String prefix;
	std::vector<Section> sections;
	ParamMenu strands;
};
