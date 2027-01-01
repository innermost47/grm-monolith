// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/pages/SettingsPage.h"
#include <algorithm>
#include "core/modules/ParameterRegistry.h"

namespace
{
	constexpr int PAD = 16, EDGE = 8, TITLE = 28, HINT = 40, CAPTION = 20, PILL = 36, GAP = 8;
	constexpr int DIAL = 84, SHORT_DIAL = ParamKnob::MIN_HEIGHT, TALL_DIAL = 104, BETWEEN = 26;
}

SettingsPage::SettingsPage(UiContext &context, ModuleControlWatcher &watched, int m)
	: ModulePage(ui::moduleColour(m)), ui(context), watcher(watched), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m))
{
}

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

void SettingsPage::call(const juce::String &name) { sections.back().name = name; }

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

void SettingsPage::lead(std::unique_ptr<juce::Component> part, int width, int height) { take(std::move(part), Kind::Lead, {}, height, width); }

void SettingsPage::follow(const juce::String &suffix)
{
	followed.add(prefix + suffix);
	ui.state.addParameterListener(prefix + suffix, this);
}

void SettingsPage::show(juce::Component &part, bool shown)
{
	for (auto &section : sections)
		for (auto &item : section.items)
			if (item.part.get() == &part && std::exchange(item.wanted, shown) != shown)
				return resized();
}

void SettingsPage::refreshKnobs()
{
	for (auto &[dial, suffix] : heard)
	{
		const auto view = watcher.view(suffix);
		dial->setView(view);
		show(*dial, dial->isInSight());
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
		if (!item.wanted)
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

int SettingsPage::Row::after() const { return kind == Kind::Dial ? 0 : GAP; }

int SettingsPage::Row::height(int width) const
{
	switch (kind)
	{
	case Kind::Fill:
	case Kind::Lead: return items.front()->least + GAP;
	case Kind::Dial: return SHORT_DIAL;
	case Kind::Switch: return SwitchRow::height(switches(), width) + GAP;
	default: return (items.front()->caption.isNotEmpty() ? CAPTION : 0) + PILL + GAP;
	}
}

juce::String SettingsPage::Row::name() const
{
	const auto &first = *items.front();
	const auto *control = dynamic_cast<const ParamControl *>(first.part.get());
	return first.caption.isNotEmpty() ? first.caption : control != nullptr ? control->getCaption() : first.part->getName();
}

int SettingsPage::Group::height(int width) const
{
	int sum = 0;
	for (const auto &row : rows)
		sum += leads() && &row == &rows.front() ? 0 : row.height(width);
	return sum;
}

void SettingsPage::resized()
{
	if (getHeight() <= 0)
		return;
	auto area = getLocalBounds().reduced(PAD, EDGE);
	std::vector<Group> groups;
	int least = 0;
	for (auto &section : sections)
	{
		section.titleArea = section.hintArea = {};
		for (auto &item : section.items)
			item.part->setVisible(item.wanted);
		if (auto rows = rowsOf(section); !rows.empty())
		{
			groups.push_back({&section, section.title.isNotEmpty() ? section.title : section.name, section.title.isNotEmpty(), std::move(rows)});
			least += (groups.back().titled ? TITLE : 0) + groups.back().height(area.getWidth());
		}
	}
	if (groups.empty() || least - groups.back().rows.back().after() <= area.getHeight())
		parts.hide();
	else
		groups = partInSight(groups, area);
	lay(groups, area);
}

std::vector<SettingsPage::Group> SettingsPage::partInSight(const std::vector<Group> &groups, juce::Rectangle<int> &area)
{
	const int room = PageParts::roomIn(area.getHeight());
	std::vector<Group> cut; // a section that is too long is continued under the name of what comes next
	std::vector<PageParts::Block> blocks;
	for (const auto &group : groups)
	{
		int taken = 0;
		for (const auto &row : group.rows)
		{
			const int height = juce::jmin(room, row.height(area.getWidth()));
			if (taken == 0 || taken + height - row.after() > room)
			{
				const bool first = taken == 0;
				cut.push_back({group.section, first ? group.name : row.name(), first && group.titled, {}});
				blocks.push_back({cut.back().name, 0, cut.back().titled ? TITLE : 0});
				taken = 0;
			}
			if (std::any_of(row.items.begin(), row.items.end(), [](const auto *item) { return item->part->isMouseOverOrDragging(true); }))
				parts.hold(cut.back().name);
			taken += height;
			cut.back().rows.push_back(row);
			blocks.back().height = taken;
		}
	}
	const auto shown = parts.offer(blocks, area);
	for (auto &section : sections)
		for (auto &item : section.items)
			item.part->setVisible(false);
	std::vector<Group> found;
	for (const int index : shown)
	{
		found.push_back(std::move(cut[static_cast<std::size_t>(index)]));
		found.back().titled &= shown.size() > 1; // alone, its name is already in the light
		for (auto &row : found.back().rows)
			for (auto *item : row.items)
				item->part->setVisible(true);
	}
	return found;
}

void SettingsPage::lay(std::vector<Group> &groups, juce::Rectangle<int> area)
{
	int fixed = 0, told = 0, dials = 0, most = 0, least = 0;
	for (const auto &group : groups)
	{
		fixed += group.titled ? TITLE : 0;
		told += group.section->hint.isNotEmpty() ? HINT : 0;
		for (const auto &row : group.rows)
			if (row.kind == Kind::Fill)
			{
				least += row.items.front()->least + GAP;
				most += row.items.front()->most + GAP;
			}
			else if (row.kind == Kind::Dial)
				++dials;
			else if (!group.leads() || &row != &group.rows.front())
				fixed += row.height(area.getWidth());
	}
	const int spare = area.getHeight() - fixed - least;
	const bool hints = spare - dials * SHORT_DIAL >= told;
	const int forDials = spare - (hints ? told : 0);
	const int dial = dials > 0 ? juce::jlimit(SHORT_DIAL, least > 0 ? DIAL : TALL_DIAL, forDials / dials) : 0;
	int rest = juce::jmax(0, forDials - dials * dial);
	const int grown = juce::jmin(rest, most - least);
	rest -= grown;
	const int between = groups.size() > 1 ? juce::jmin(BETWEEN, rest / (static_cast<int>(groups.size()) - 1)) : 0;
	for (auto &group : groups)
	{
		auto &section = *group.section;
		if (group.titled)
			section.titleArea = area.removeFromTop(TITLE);
		if (hints && section.hint.isNotEmpty())
			section.hintArea = area.removeFromTop(HINT);
		for (auto &row : group.rows)
		{
			if (row.kind == Kind::Lead)
			{
				const auto &item = *row.items.front();
				const bool beside = group.leads() && &row == &group.rows.front();
				auto line = beside ? section.titleArea : area.removeFromTop(item.least + GAP).withTrimmedBottom(GAP);
				line = (beside ? line.removeFromRight(juce::jmin(line.getWidth() / 2, item.most)) : line.removeFromLeft(item.most)).withSizeKeepingCentre(juce::jmin(line.getWidth(), item.most), item.least);
				item.part->setBounds(line);
				continue;
			}
			if (row.kind == Kind::Fill)
			{
				const auto &item = *row.items.front(); // each takes its share of what is left
				item.part->setBounds(area.removeFromTop(item.least + (most > least ? grown * (item.most - item.least) / (most - least) : 0)));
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
	repaint();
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
