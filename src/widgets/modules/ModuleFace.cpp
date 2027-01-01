// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/modules/ModuleFace.h"
#include "widgets/mapping/MappingNames.h"
#include "PluginProcessor.h"
#include "core/bodies/BodyConstants.hpp"
#include "core/modules/ModuleInstrument.h"
#include "core/modules/ParameterRegistry.h"
#include "models/bodies/ModuleGeom.hpp"
#include "widgets/modules/ModuleTabs.h"

namespace
{
	constexpr int GAP = 10, LEFT = 440, RIGHT = 330, PILL = 38, HEAD = 46, TABS = 40;
	constexpr float CORNER = 18.0f;
}

ModuleFace::ModuleFace(UiContext &context, int m)
	: ui(context), module(m), prefix(instrument::ParameterRegistry::modulePrefix(m)), watcher(context.state, prefix, [this] { refresh(); }), power(context.state, prefix, ui::moduleColour(m)),
	  body(context, m),
	  geom(context, prefix + "geom", ui::moduleColour(m), instrument::GEOM_OFF + 1), material(context, m), exciter(context, prefix + "exciter", ui::moduleColour(m)),
	  stand(context, m, instrument::body::KIND_ID), table(context, m, instrument::body::WOOD_ID), bridge(context, m, instrument::body::CARRIER_ID),
	  sounds(context, m), dice(context, m), player(context, m), played(ui::IconId::hand, "Play it here: a click on the drawing sounds it where it is touched. Off, the points of the drawing are pulled.", IconButton::Behaviour::toggle),
	  sides("Side", {"Gestures", "Breath", "Listens"}), gestures(context, m, GestureSlot::Layout::Page), breath(context, watcher, m), listens(context, m)
{
	auto &place = ui.view.focusOf(module);
	if (place.topic.load() == instrument::FocusPlace::UNOPENED)
		place.topic.store(static_cast<int>(instrument::FocusTopic::Sound));
	power.addMouseListener(this, true);
	ui.spots.add(power, MappingNames::knob(power.getName()));
	geom.onPick = [this] { power.switchOn(); };
	sides.onChoose = [this](int index) { ui.view.focusOf(module).side.store(index); showSide(index); };
	for (auto *part : std::initializer_list<juce::Component *>{&power, &sounds, &dice, &player, &played, &geom, &material, &exciter, &sides})
		addAndMakeVisible(part);
	addChildComponent(stand);
	addChildComponent(table);
	addChildComponent(bridge);
	addAndMakeVisible(body);
	body.setGround(HEAD, CORNER, true);
	body.toBack();
	played.setName(prefix + "played");
	played.setToggleState(ui.view.bodyPlayed.load(), juce::dontSendNotification);
	played.onClick = [this]
	{
		ui.view.bodyPlayed.store(played.getToggleState());
		body.setPlayed(played.getToggleState());
	};
	body.setPlayed(played.getToggleState());
	for (auto *part : std::initializer_list<juce::Component *>{&gestures, &breath, &listens})
		addChildComponent(part);
	sides.choose(ui.view.focusOf(module).side.load(), false);
	showSide(sides.getChosen());
	refresh();
}

void ModuleFace::showSide(int index)
{
	gestures.setVisible(index == static_cast<int>(instrument::FocusSide::Gestures));
	breath.setVisible(index == static_cast<int>(instrument::FocusSide::Breath));
	listens.setVisible(index == static_cast<int>(instrument::FocusSide::Listens));
}

void ModuleFace::showPage(instrument::FocusTopic topic)
{
	shown = topic;
	exciterShown = watcher.exciter();
	page.reset();
	page = ModulePages::make(topic, ui, watcher, module);
	page->remember(ui.view.focusOf(module).parts[static_cast<size_t>(topic)]);
	page->setName(prefix + "page");
	addAndMakeVisible(*page);
	resized();
}

// The tabs follow the body and what excites it; keep the requested topic if temporarily unavailable.
void ModuleFace::refreshPages()
{
	topics = ModulePages::of(watcher);
	juce::StringArray names;
	for (const auto topic : topics)
		names.add(ModulePages::nameOf(topic, watcher));
	if (names != topicNames)
	{
		topicNames = names;
		tabs = std::make_unique<Segments>("Pages", names);
		tabs->setLit(ui::moduleColour(module), juce::Colour(ui::palette().obsidian));
		tabs->onChoose = [this](int index)
		{
			const auto topic = topics[static_cast<std::size_t>(index)];
			ui.view.focusOf(module).topic.store(static_cast<int>(topic));
			if (topic != shown)
				showPage(topic);
		};
		addAndMakeVisible(*tabs);
	}
	const auto wanted = std::find(topics.begin(), topics.end(), static_cast<instrument::FocusTopic>(ui.view.focusOf(module).topic.load()));
	const auto topic = wanted == topics.end() ? instrument::FocusTopic::Sound : *wanted;
	tabs->choose(static_cast<int>(std::find(topics.begin(), topics.end(), topic) - topics.begin()), false);
	if (topic != shown || (topic == instrument::FocusTopic::Source && watcher.exciter() != exciterShown))
		showPage(topic);
	else
		page->refresh();
}

void ModuleFace::refresh()
{
	const bool off = watcher.bodyOff();
	material.refresh(watcher);
	exciter.setEnabled(!off);
	const juce::String wanted(off ? std::string() : instrument::ModuleInstrument::suffix(geom.getChoice(), watcher.exciter(), ui.state.getRawParameterValue(prefix + "keytrack")->load() >= 0.5f));
	if (instrument == nullptr ? wanted.isNotEmpty() : instrument->getParameterId() != prefix + wanted)
	{
		instrument.reset();
		if (wanted.isNotEmpty())
		{
			instrument = std::make_unique<InstrumentMenu>(ui, module, wanted.toStdString());
			addAndMakeVisible(*instrument);
		}
	}
	if (instrument != nullptr)
		instrument->refresh();
	stand.refresh();
	stand.setVisible(!off && watcher.hasStringOptions());
	table.setVisible(stand.isVisible());
	bridge.setVisible(stand.isVisible());
	for (auto *part : {&table, &bridge})
		part->setEnabled(watcher.hasBody());
	refreshPages();
	breath.refresh();
	resized();
	repaint();
}

void ModuleFace::paint(juce::Graphics &g)
{
	for (const auto &panel : {juce::Rectangle<int>(0, 0, LEFT, getHeight()), sheet, side})
		ui::drawModuleFrame(g, panel.toFloat(), module);
}

void ModuleFace::resized()
{
	auto area = getLocalBounds();
	auto left = area.removeFromLeft(LEFT).reduced(12);
	area.removeFromLeft(GAP);
	side = area.removeFromRight(RIGHT);
	area.removeFromRight(GAP);
	sheet = area;
	left.removeFromTop(ModuleTabs::HEIGHT + 8); // the tabs of the page
	const auto pair = [](juce::Rectangle<int> row, juce::Component &one, juce::Component *two)
	{
		if (two == nullptr)
			return one.setBounds(row);
		one.setBounds(row.removeFromLeft((row.getWidth() - 8) / 2));
		row.removeFromLeft(8);
		two->setBounds(row);
	};
	pair(left.removeFromBottom(PILL), exciter, instrument.get());
	left.removeFromBottom(6);
	if (stand.isVisible())
	{
		auto row = left.removeFromBottom(PILL);
		const int third = (row.getWidth() - 16) / 3;
		for (auto *part : {&stand, &table})
		{
			part->setBounds(row.removeFromLeft(third));
			row.removeFromLeft(8);
		}
		bridge.setBounds(row);
		left.removeFromBottom(6);
	}
	pair(left.removeFromBottom(PILL), geom, &material);
	left.removeFromBottom(8);
	picture = left;
	auto top = picture.reduced(12, 0).withTrimmedTop(juce::jlimit(0, 10, (picture.getHeight() - 32) / 2)).withHeight(32);
	power.setBounds(top.removeFromLeft(44).withSizeKeepingCentre(44, 24));
	sounds.setBounds(top.removeFromRight(32));
	top.removeFromRight(6);
	dice.setBounds(top.removeFromRight(32));
	top.removeFromRight(6);
	player.setBounds(top.removeFromRight(32));
	top.removeFromRight(6);
	played.setBounds(top.removeFromRight(32));
	body.setBounds(picture);
	auto pages = sheet;
	if (tabs)
		tabs->setBounds(pages.removeFromTop(12 + TABS).withTrimmedTop(12).reduced(12, 0));
	if (page)
		page->setBounds(pages);
	auto inner = side.reduced(16, 12);
	sides.setBounds(inner.removeFromTop(40));
	inner.removeFromTop(12);
	gestures.setBounds(inner);
	breath.setBounds(inner);
	listens.setBounds(inner);
}

void ModuleFace::mouseDown(const juce::MouseEvent &e)
{
	if (e.mods.isPopupMenu() && e.eventComponent == &power && ui.learn)
		ui.learn(power.getName(), &power);
}
