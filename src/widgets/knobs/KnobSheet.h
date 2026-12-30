// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <memory>
#include <vector>
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/knobs/SwitchRow.h"
#include "widgets/pages/ModulePage.h"

// Every knob of a module that is heard, by section, with its value when there is room. The switches of a section stand
// together under its knobs. A short sheet drops the titles, a shorter one shows its sections in parts.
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
		std::vector<bool> heard; // of the controls, in sight or in another part of the sheet
		int top = 0;
		bool shown = true, titled = true;

		bool isCalled(const char *name) const { return title == name; }
		void keep(bool inSight);

		std::vector<ParamControl *> knobs() const; // that are heard
		SwitchRow::Switches switches() const;	   // too
	};
	int columnsIn(int width) const;
	using Shown = std::vector<Section *>;
	Shown shownSections();
	// Rows of knobs, and the px that have no choice: titles and switches.
	static void count(const Shown &shown, int columns, int width, int &rows, int &titles, int &fixed);
	void stack(const Shown &shown, juce::Rectangle<int> area, int columns);
	Shown partInSight(const Shown &shown, juce::Rectangle<int> &area, int columns);
	static void lay(const std::vector<juce::Component *> &cells, juce::Rectangle<int> area, int columns, int row);
	bool flow(juce::Rectangle<int> area, int columns); // one after the other, without titles, if the knobs can still be read

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	const juce::String prefix;
	std::vector<Section> sections;
	ParamMenu strands;
	bool stranded = false; // they are heard
};
