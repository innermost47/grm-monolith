// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <functional>
#include <memory>
#include <vector>
#include "widgets/modules/ModuleControlWatcher.h"
#include "widgets/knobs/ParamKnob.h"
#include "widgets/knobs/ParamMenu.h"
#include "widgets/knobs/SwitchRow.h"
#include "widgets/pages/ModulePage.h"

// A page made of sections: lists, then knobs, then switches together under them, laid out to fill the room it is given. It
// never scrolls: when it is short, its hints go first, then the values under the knobs; shorter still, it shows its sections in
// parts.
class SettingsPage : public ModulePage, private juce::AsyncUpdater, private juce::AudioProcessorValueTreeState::Listener
{
public:
	SettingsPage(UiContext &context, ModuleControlWatcher &watcher, int module);
	~SettingsPage() override;

	void paint(juce::Graphics &g) override;
	void resized() override;

protected:
	// What follows belongs to it. `lists`, `dials`: how many stand on a row.
	void section(const juce::String &title, int lists = 2, int dials = 6);
	void call(const juce::String &name); // the last section, which has no title, where it needs a name
	void say(int section, const juce::String &hint);
	ParamMenu &menu(const juce::String &suffix, const juce::String &caption, const juce::String &tip = {});
	template <class Menu>
	Menu &menu(std::unique_ptr<Menu> made, const juce::String &caption, const juce::String &tip = {})
	{
		auto &added = *made;
		added.getPill().setTooltip(tip);
		take(std::move(made), Kind::List, caption);
		return added;
	}
	ParamKnob &knob(const juce::String &suffix, const juce::String &caption, const juce::String &tip = {});
	// Knobs of the module that belong to the subject: named and shown as the body and the exciter say (ModuleControls).
	void knobs(std::initializer_list<const char *> suffixes);
	ParamKnob &dial(const juce::String &suffix); // one of those
	ParamSwitch &toggle(const juce::String &suffix, const juce::String &caption, const juce::String &tip = {});
	juce::TextButton &button(const juce::String &text, std::function<void()> onClick, const juce::String &tip = {});
	// Takes the height the rest leaves, between two bounds.
	void fill(std::unique_ptr<juce::Component> part, int least, int most);
	// What decides of all its section: beside its title, or on a line of its own where the title is not shown.
	void lead(std::unique_ptr<juce::Component> part, int width, int height);
	// Refreshes the page after each change of a parameter that decides what the others mean.
	void follow(const juce::String &suffix);
	void show(juce::Component &part, bool shown); // lays the page out again if that changes anything
	void refreshKnobs();

	int read(const juce::String &suffix) const { return juce::roundToInt(ui.state.getRawParameterValue(prefix + suffix)->load()); }

	UiContext &ui;
	ModuleControlWatcher &watcher;
	const int module;
	const juce::String prefix;

private:
	enum class Kind { List, Dial, Switch, Fill, Lead };
	struct Item
	{
		std::unique_ptr<juce::Component> part;
		Kind kind;
		juce::String caption;
		int least = 0, most = 0;
		bool wanted = true; // on the page, in sight or in another part of it
	};
	struct Section
	{
		juce::String title, name, hint;
		int lists = 2, dials = 6;
		std::vector<Item> items;
		juce::Rectangle<int> titleArea, hintArea;
	};
	// A run of the same kind on one line.
	struct Row
	{
		Kind kind;
		std::vector<Item *> items;
		SwitchRow::Switches switches() const;
		juce::String name() const;	  // that of its first control
		int height(int width) const; // px it takes at least, what follows it included
		int after() const;			 // px of those that follow it
	};
	// Rows that stay together: a section, or what a short page cuts of it.
	struct Group
	{
		Section *section;
		juce::String name;
		bool titled;
		std::vector<Row> rows;
		bool leads() const { return titled && !rows.empty() && rows.front().kind == Kind::Lead; } // on the line of its title
		int height(int width) const;
	};
	void parameterChanged(const juce::String &, float) override { triggerAsyncUpdate(); }
	void handleAsyncUpdate() override { refresh(); }
	static std::vector<Row> rowsOf(Section &section);
	std::vector<Group> partInSight(const std::vector<Group> &groups, juce::Rectangle<int> &area);
	void lay(std::vector<Group> &groups, juce::Rectangle<int> area);
	void take(std::unique_ptr<juce::Component> part, Kind kind, const juce::String &caption = {}, int least = 0, int most = 0);

	std::vector<Section> sections;
	std::vector<std::pair<ParamKnob *, std::string>> heard; // whose meaning follows the body
	juce::StringArray followed;
};
