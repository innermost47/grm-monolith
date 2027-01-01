// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#pragma once
#include <optional>
#include <vector>
#include "widgets/projects/LibraryMenu.h"
#include "widgets/shell/MenuPill.h"
#include "widgets/knobs/ParamWatch.h"
#include "style/MenuPlace.h"

// A pill that names what is there now, among what comes with the plugin and what the user keeps. Its menu takes one, saves
// what is there, deletes one. An `Item` has a name, a short one for the pill, a family, and tells whether it is another.
template <class Item>
class LibraryPill : public MenuPill, private FrameClock::Listener
{
public:
	struct Source
	{
		juce::String thing, whose; // what is saved ("tuning"), and of what ("Alpha")
		juce::String about;		   // the tooltip: "Scale of Alpha"
		juce::StringArray knobs;   // the parameters it is made of
		const instrument::PresetLibrary &files;
		const std::vector<Item> &factory;
		std::function<Item()> now;
		std::function<void(const Item &)> give; // in one undo
		std::function<bool(const juce::String &name, const Item &)> save;
		std::function<std::optional<Item>(const juce::String &name)> read;
	};

	LibraryPill(UiContext &context, const juce::String &name, Source from)
		: MenuPill(name), clock(context.frames), source(std::move(from)), library(context, *this, source.files, source.thing, source.whose), moved(context.state)
	{
		library.onSave = [this](const juce::String &under) { return source.save(under, source.now()); };
		library.onTake = [this](const juce::String &wanted)
		{
			const auto item = source.read(wanted);
			if (item)
				source.give(*item);
			return item.has_value();
		};
		library.onChange = [this] { readMine(); };
		onClick = [this]
		{
			auto list = menu();
			list.showMenuAsync(ui::choiceOptions(*this, list));
		};
		for (const auto &id : source.knobs)
			moved.add(id);
		readMine();
		clock.add(this);
	}
	~LibraryPill() override { clock.remove(this); }

	juce::PopupMenu menu() // each line does what it says
	{
		readMine(); // another window may have saved one
		juce::PopupMenu all;
		const auto *current = known();
		int id = 0;
		const auto prepare = [&](juce::PopupMenu::Item &line, const Item &item)
		{
			line.setID(++id).setTicked(&item == current);
			dress(line, item);
		};
		library.addTo(all, [&](juce::PopupMenu::Item &line, const juce::String &wanted)
		{
			for (const auto &item : mine)
				if (wanted == juce::String(item.name))
					return prepare(line, item);
		});
		const juce::Component::SafePointer<LibraryPill> self(this);
		std::string family;
		for (const auto &item : source.factory)
		{
			if (std::exchange(family, item.family) != item.family)
				all.addSectionHeader(juce::String(family));
			juce::PopupMenu::Item line{juce::String(item.name)};
			line.action = [self, &item] { if (self) self->source.give(item); };
			prepare(line, item);
			all.addItem(std::move(line));
		}
		addMore(all);
		return all;
	}

protected:
	virtual void dress(juce::PopupMenu::Item &, const Item &) const {} // a picture, if it has one
	virtual void addMore(juce::PopupMenu &) {}						   // lines of its own, under the others
	virtual juce::String unnamed() const { return "Edited"; }		   // what is there has no name
	virtual bool changed() { return false; }						   // for what no parameter tells
	const Source &getSource() const { return source; }
	virtual const Item *known() const // the one that is there now
	{
		const auto now = source.now();
		for (const auto *list : {&source.factory, &mine})
			for (const auto &item : *list)
				if (item.sameAs(now))
					return &item;
		return nullptr;
	}

private:
	void frame(double) override
	{
		if (isShowing() && (moved.moved() || changed()))
			tell();
	}

	void readMine()
	{
		mine.clear();
		for (const auto &name : source.files.names())
			if (auto item = source.read(name))
				mine.push_back(std::move(*item));
		tell();
	}

	void tell()
	{
		const auto *item = known();
		setChoice(item != nullptr ? juce::String(item->shortName) : unnamed());
		setTooltip(source.about + ": " + (item != nullptr ? juce::String(item->name) : juce::String("set by hand")));
	}

	FrameClock &clock;
	const Source source;
	LibraryMenu library;
	std::vector<Item> mine;
	ParamWatch moved;
};
