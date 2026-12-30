// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/home/HomeRows.h"
#include "models/window/ui.hpp"
#include "style/MenuPlace.h"

void HomeRows::clear()
{
	rows.clear();
	message.clear();
}

void HomeRows::line(const juce::String &name, const juce::String &tells)
{
	Row row;
	row.name = name;
	row.tells = tells;
	rows.push_back(std::move(row));
}

MenuPill &HomeRows::menu(const juce::String &name, const juce::String &choice, std::function<void(juce::PopupMenu &)> fill)
{
	line(name);
	auto pill = std::make_unique<MenuPill>(name);
	auto &added = *pill;
	added.setChoice(choice);
	added.onClick = [&added, fill = std::move(fill)]
	{
		juce::PopupMenu list;
		fill(list);
		list.showMenuAsync(ui::choiceOptions(added, list));
	};
	addAndMakeVisible(added);
	rows.back().control = std::move(pill);
	return added;
}

AnalogSwitch &HomeRows::toggle(const juce::String &name, bool on, std::function<void(bool)> change)
{
	line(name);
	auto lever = std::make_unique<AnalogSwitch>(juce::Colour(ui::palette().gold));
	auto &added = *lever;
	added.setName(name);
	added.setClickingTogglesState(true);
	added.setToggleState(on, juce::dontSendNotification);
	added.onClick = [&added, change = std::move(change)] { change(added.getToggleState()); };
	addAndMakeVisible(added);
	rows.back().control = std::move(lever);
	return added;
}

juce::TextButton &HomeRows::button(const juce::String &text, std::function<void()> onClick)
{
	auto made = std::make_unique<juce::TextButton>(text);
	auto &added = *made;
	added.onClick = std::move(onClick);
	addAndMakeVisible(added);
	rows.back().buttons.push_back(std::move(made));
	return added;
}

void HomeRows::place(const juce::String &name, std::unique_ptr<juce::Component> control)
{
	line(name);
	addAndMakeVisible(*control);
	rows.back().control = std::move(control);
}

int HomeRows::rowHeight() const
{
	const int caption = message.isEmpty() ? 0 : ROW + GAP;
	return rows.empty() ? ROW : juce::jlimit(6, ROW, (getHeight() - caption) / static_cast<int>(rows.size()));
}

void HomeRows::say(const juce::String &told)
{
	message = told;
	repaint();
}

void HomeRows::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setFont(juce::FontOptions(16.0f));
	auto area = getLocalBounds();
	for (const auto &row : rows)
	{
		auto line = area.removeFromTop(rowHeight());
		g.setColour(juce::Colour(p.darkGrey).withAlpha(0.5f));
		g.fillRect(line.removeFromBottom(1));
		g.setColour(juce::Colour(p.warmWhite));
		g.drawFittedText(row.name, line.removeFromLeft(row.tells.isEmpty() && row.control == nullptr ? getWidth() : NAME - GAP), juce::Justification::centredLeft, 1, 0.8f);
		if (row.tells.isNotEmpty())
		{
			g.setColour(juce::Colour(p.mediumGrey).brighter(0.3f));
			g.drawFittedText(row.tells, line.withTrimmedLeft(GAP).withTrimmedRight(static_cast<int>(row.buttons.size()) * (BUTTON + GAP)), juce::Justification::centredLeft, 2, 0.75f);
		}
	}
	g.setColour(juce::Colour(p.gold));
	g.drawFittedText(message, area.reduced(0, GAP), juce::Justification::topLeft, 3);
}

void HomeRows::resized()
{
	auto area = getLocalBounds();
	for (auto &row : rows)
	{
		auto line = area.removeFromTop(rowHeight()).withSizeKeepingCentre(getWidth(), juce::jmin(CONTROL, rowHeight() - 6));
		for (auto button = row.buttons.rbegin(); button != row.buttons.rend(); ++button)
		{
			(*button)->setBounds(line.removeFromRight(BUTTON));
			line.removeFromRight(GAP);
		}
		line.removeFromLeft(NAME);
		if (auto *lever = dynamic_cast<AnalogSwitch *>(row.control.get()))
			lever->setBounds(line.removeFromLeft(46).withSizeKeepingCentre(46, 24));
		else if (dynamic_cast<MenuPill *>(row.control.get()) == nullptr && row.control != nullptr)
			row.control->setBounds(line);
		else if (row.control != nullptr)
			row.control->setBounds(line.removeFromLeft(juce::jmin(line.getWidth(), MENU)));
	}
}
