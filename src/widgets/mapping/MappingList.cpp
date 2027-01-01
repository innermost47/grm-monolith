// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/mapping/MappingList.h"
#include "PluginProcessor.h"
#include "widgets/shell/Deletion.h"

using instrument::MappingLink;
using instrument::MappingTarget;

namespace { constexpr int GAP = 8, BAR = 6; } // px

MappingList::MappingList(UiContext &context) : ui(context), times(context.processor.getMidiLearnManager().heard().times)
{
	setName("Mapping list");
	window.setViewedComponent(&stacked, false);
	window.setScrollBarsShown(true, false);
	window.setScrollBarThickness(BAR);
	window.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::never);
	addAndMakeVisible(window);
	follow(0.0);
}

void MappingList::rewrite(const std::vector<MappingLink> &table)
{
	const auto place = window.getViewPosition();
	cards.clear();
	for (auto first = table.begin(); first != table.end();)
	{
		const auto last = std::find_if(first, table.end(), [first](const auto &link) { return link.control != first->control; });
		auto card = std::make_unique<MappingCard>(ui, first->control, std::vector<MappingLink>(first, last));
		card->onPoint = [this](const auto &target) { if (onPoint) onPoint(target); };
		card->onReplace = [this, control = first->control] { if (onReplace) onReplace(control); };
		stacked.addAndMakeVisible(*card);
		cards.push_back(std::move(card));
		first = last;
	}
	stack();
	window.setViewPosition(place);
}

void MappingList::stack()
{
	int y = 0;
	const int width = juce::jmax(1, getWidth() - BAR - 4);
	for (auto &card : cards)
	{
		card->setBounds(0, y, width, card->height());
		y += card->height() + GAP;
	}
	stacked.setSize(width, juce::jmax(1, y));
}

void MappingList::resized()
{
	window.setBounds(getLocalBounds());
	stack();
}

void MappingList::follow(double elapsed)
{
	const auto &learn = ui.processor.getMidiLearnManager();
	const auto now = learn.table();
	const bool same = now.size() == shown.size() && std::equal(now.begin(), now.end(), shown.begin(), [](const auto &a, const auto &b) { return a.target == b.target && a.control == b.control; });
	if (!same || version != ui.modules.version())
	{
		version = ui.modules.version();
		shown = now;
		if (onPoint)
			onPoint({});
		rewrite(now);
	}
	else if (!(now == shown))
	{
		shown = now;
		auto link = shown.begin();
		for (auto &card : cards)
			for (const auto &line : card->getLines())
				line->show(*link++);
	}
	if (const auto heard = learn.heard(); std::exchange(times, heard.times) != heard.times)
		for (auto &card : cards)
			if (learn.matches(card->getControl(), instrument::MidiLearnManager::packedOf(heard.control)))
			{
				card->flash();
				show(*card);
			}
	for (auto &card : cards)
		card->follow(elapsed);
}

void MappingList::show(juce::Component &part)
{
	const auto area = stacked.getLocalArea(&part, part.getLocalBounds());
	const auto seen = window.getViewArea();
	if (area.getY() < seen.getY() || area.getHeight() > seen.getHeight())
		window.setViewPosition(0, area.getY());
	else if (area.getBottom() > seen.getBottom())
		window.setViewPosition(0, area.getBottom() - seen.getHeight());
}

void MappingList::reveal(const MappingTarget &target)
{
	for (auto &card : cards)
		for (const auto &line : card->getLines())
			if (line->getLink().target == target)
			{
				card->flash();
				return show(*line);
			}
}

void MappingList::forgetAll()
{
	Deletion::ask(ui, *this, "MIDI mapping", juce::String("Forget what every controller moves, and what every pad presses?") + Deletion::UNDO, [this]
	{
		ui.processor.getMidiLearnManager().clearAll();
		ui.processor.edits().captureMappings();
	}, "Forget");
}
