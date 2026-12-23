// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "SettingsPage.h"
#include <algorithm>
#include "../../core/ParameterRegistry.h"

namespace
{
	constexpr int PAD = 16, EDGE = 8, TITLE = 28, HINT = 40, CAPTION = 20, PILL = 36, GAP = 8;
	constexpr int DIAL = 84, SHORT_DIAL = ParamKnob::MIN_HEIGHT, TALL_DIAL = 104, BETWEEN = 26;
}

SettingsPage::SettingsPage(UiContext &context, ModuleControlWatcher &watched, int m)
	: ui(context), watcher(watched), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)) {}

SettingsPage::~SettingsPage()
{
	cancelPendingUpdate();
	for (const auto &id : followed)
		ui.state.removeParameterListener(id, this);
}

void SettingsPage::section(const juce::String &title, int lists, int dials)
{
	Section added;
	added.title = title;
	added.lists = lists;
	added.dials = dials;
	sections.push_back(std::move(added));
}

void SettingsPage::say(int index, const juce::String &hint)
{
	auto &told = sections[static_cast<std::size_t>(index)].hint;
	if (told == hint)
		return;
	const bool moves = told.isEmpty() || hint.isEmpty();
	told = hint;
	if (moves)
		resized();
	repaint();
}

void SettingsPage::take(std::unique_ptr<juce::Component> part, Kind kind, const juce::String &caption, int least, int most)
{
	addAndMakeVisible(*part);
	sections.back().items.push_back({std::move(part), kind, caption, least, most});
}

ParamMenu &SettingsPage::menu(const juce::String &suffix, const juce::String &caption, const juce::String &tip)
{
	return menu(std::make_unique<ParamMenu>(ui, prefix + suffix, ui::moduleColour(module)), caption, tip);
}

ParamKnob &SettingsPage::knob(const juce::String &suffix, const juce::String &caption, const juce::String &tip)
{
	auto made = std::make_unique<ParamKnob>(ui, prefix + suffix, ui::moduleColour(module));
	auto &added = *made;
	if (caption.isNotEmpty())
		added.setCaption(caption);
	added.getSlider().setTooltip(tip);
	take(std::move(made), Kind::Dial);
	return added;
}

void SettingsPage::knobs(std::initializer_list<const char *> suffixes)
{
	for (const char *suffix : suffixes)
		heard.emplace_back(&knob(suffix, {}), suffix);
}

ParamKnob &SettingsPage::dial(const juce::String &suffix)
{
	return *std::find_if(heard.begin(), heard.end(), [&suffix](const auto &one) { return suffix == juce::String(one.second); })->first;
}

ParamSwitch &SettingsPage::toggle(const juce::String &suffix, const juce::String &caption, const juce::String &tip)
{
	auto made = std::make_unique<ParamSwitch>(ui, prefix + suffix, ui::moduleColour(module));
	auto &added = *made;
	added.setCaption(caption);
	added.getButton().setTooltip(tip);
	take(std::move(made), Kind::Switch);
	return added;
}

juce::TextButton &SettingsPage::button(const juce::String &text, std::function<void()> onClick, const juce::String &tip)
{
	auto made = std::make_unique<juce::TextButton>(text);
	auto &added = *made;
	added.onClick = std::move(onClick);
	added.setTooltip(tip);
	take(std::move(made), Kind::List);
	return added;
}

void SettingsPage::fill(std::unique_ptr<juce::Component> part, int least, int most) { take(std::move(part), Kind::Fill, {}, least, most); }

void SettingsPage::follow(const juce::String &suffix)
{
	followed.add(prefix + suffix);
	ui.state.addParameterListener(prefix + suffix, this);
}

void SettingsPage::show(juce::Component &part, bool shown)
{
	if (part.isVisible() == shown)
		return;
	part.setVisible(shown);
	resized();
	repaint();
}

void SettingsPage::refreshKnobs()
{
	for (auto &[dial, suffix] : heard)
	{
		const auto view = watcher.view(suffix);
		dial->setView(view);
		show(*dial, view.heard);
	}
}

SwitchRow::Switches SettingsPage::Row::switches() const
{
	SwitchRow::Switches found;
	for (const auto *item : items)
		found.push_back(static_cast<ParamSwitch *>(item->part.get()));
	return found;
}

std::vector<SettingsPage::Row> SettingsPage::rowsOf(Section &section)
{
	std::vector<Row> rows;
	Row switches{Kind::Switch, {}}; // those that stand among knobs come under them
	const auto lay = [&]
	{
		if (!switches.items.empty())
			rows.push_back(std::exchange(switches, {Kind::Switch, {}}));
	};
	for (auto &item : section.items)
	{
		if (!item.part->isVisible())
			continue;
		if (item.kind == Kind::Switch)
		{
			switches.items.push_back(&item);
			continue;
		}
		if (item.kind != Kind::Dial)
			lay();
		const int most = item.kind == Kind::List ? section.lists : item.kind == Kind::Dial ? section.dials : 1;
		if (rows.empty() || rows.back().kind != item.kind || static_cast<int>(rows.back().items.size()) >= most)
			rows.push_back({item.kind, {}});
		rows.back().items.push_back(&item);
	}
	lay();
	return rows;
}

void SettingsPage::resized()
{
	if (getHeight() <= 0)
		return;
	auto area = getLocalBounds().reduced(PAD, EDGE);
	std::vector<std::vector<Row>> laid;
	int fixed = 0, told = 0, dials = 0, least = 0, most = 0, shown = 0;
	for (auto &section : sections)
	{
		laid.push_back(rowsOf(section));
		if (laid.back().empty())
			continue;
		++shown;
		fixed += section.title.isNotEmpty() ? TITLE : 0;
		told += section.hint.isNotEmpty() ? HINT : 0;
		for (const auto &row : laid.back())
			if (row.kind == Kind::Fill)
			{
				least += row.items.front()->least + GAP;
				most += row.items.front()->most + GAP;
			}
			else if (row.kind == Kind::Dial)
				++dials;
			else if (row.kind == Kind::Switch)
				fixed += SwitchRow::height(row.switches(), area.getWidth()) + GAP;
			else
				fixed += (row.items.front()->caption.isNotEmpty() ? CAPTION : 0) + PILL + GAP;
	}
	const int spare = area.getHeight() - fixed - least;
	hints = spare - dials * SHORT_DIAL >= told;
	const int forDials = spare - (hints ? told : 0);
	const int dial = dials > 0 ? juce::jlimit(SHORT_DIAL, least > 0 ? DIAL : TALL_DIAL, forDials / dials) : 0;
	int rest = juce::jmax(0, forDials - dials * dial);
	const int grown = juce::jmin(rest, most - least);
	rest -= grown;
	const int between = shown > 1 ? juce::jmin(BETWEEN, rest / (shown - 1)) : 0;
	for (std::size_t s = 0; s < sections.size(); ++s)
	{
		auto &section = sections[s];
		section.titleArea = section.hintArea = {};
		if (laid[s].empty())
			continue;
		if (section.title.isNotEmpty())
			section.titleArea = area.removeFromTop(TITLE);
		if (hints && section.hint.isNotEmpty())
			section.hintArea = area.removeFromTop(HINT);
		for (auto &row : laid[s])
		{
			if (row.kind == Kind::Fill)
			{
				row.items.front()->part->setBounds(area.removeFromTop(row.items.front()->least + grown));
				area.removeFromTop(GAP);
				continue;
			}
			if (row.kind == Kind::Switch)
			{
				const auto switches = row.switches();
				SwitchRow::lay(switches, area.removeFromTop(SwitchRow::height(switches, area.getWidth())));
				area.removeFromTop(GAP);
				continue;
			}
			const int columns = row.kind == Kind::List ? section.lists : section.dials;
			const bool named = row.kind == Kind::List && row.items.front()->caption.isNotEmpty();
			auto line = area.removeFromTop(row.kind == Kind::List ? (named ? CAPTION : 0) + PILL : dial);
			if (row.kind == Kind::List)
				area.removeFromTop(GAP);
			for (std::size_t i = 0; i < row.items.size(); ++i)
			{
				const int from = line.getWidth() * static_cast<int>(i) / columns, to = line.getWidth() * static_cast<int>(i + 1) / columns;
				auto cell = line.withX(line.getX() + from).withWidth(to - from);
				if (row.kind == Kind::List)
					cell = cell.removeFromBottom(PILL).withTrimmedRight(static_cast<int>(i) + 1 < columns ? GAP : 0);
				row.items[i]->part->setBounds(cell);
			}
		}
		area.removeFromTop(between);
	}
}

void SettingsPage::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const ui::Typography type;
	for (const auto &section : sections)
	{
		if (!section.titleArea.isEmpty())
		{
			g.setColour(ui::moduleInk(module));
			g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
			g.drawText(section.title, section.titleArea, juce::Justification::centredLeft);
		}
		g.setFont(juce::FontOptions(type.regular));
		if (!section.hintArea.isEmpty())
		{
			g.setColour(juce::Colour(p.mediumGrey));
			g.drawFittedText(section.hint, section.hintArea, juce::Justification::topLeft, 2, 0.9f);
		}
		for (const auto &item : section.items)
			if (item.part->isVisible() && item.caption.isNotEmpty())
			{
				g.setColour(juce::Colour(p.mediumGrey).withMultipliedAlpha(item.part->isEnabled() ? 1.0f : 0.5f));
				g.drawText(item.caption, item.part->getBounds().translated(0, -CAPTION).withHeight(CAPTION), juce::Justification::centredLeft);
			}
	}
}
