// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomPage.h"
#include "PluginProcessor.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/keys/RoomKeyConstants.hpp"
#include "models/window/ui.hpp"

namespace
{
	constexpr int GAP = 10, PANEL = 452, PILL = 38, TITLE = 34, NAME = 68, LEFT = 114;
	constexpr int WALLS = TITLE + 3 * PILL + 14, PLACE = TITLE + ListensPanel::heightFor(instrument::input::visible), KEYS = TITLE + 236, BETWEEN = 34;
	constexpr int ALL = WALLS + PLACE + KEYS;
	juce::Colour gold() { return juce::Colour(ui::palette().gold); }
}

RoomPage::RoomPage(UiContext &context)
	: ui(context), plan(context, true), closer(plan), power(context, instrument::ROOM_ON_ID, gold()), keyed(context, instrument::ROOM_KEY_ID, gold()), walls(context, "coup_walls", gold()),
	  floor(context, "coup_floor", gold()), ceiling(context, "coup_ceiling", gold()), size(context, "coup_room", gold()), furnish(context, "coup_furnish", gold()),
	  depth(context, instrument::ROOM_KEY_DEPTH_ID, gold()), phase(context, instrument::ROOM_KEY_PHASE_ID, gold()), keys(context), layouts(context), subjects("Subjects", {"Walls", "Place", "Keys"}), instrument(context, 0)
{
	setName("Room");
	power.setCaption("On");
	size.setCaption("Size");
	furnish.setCaption("Furnish");
	keyed.setCaption("Keys move them");
	phase.setText([](double degrees) { return juce::String(juce::roundToInt(degrees)) + juce::String::fromUTF8("\xc2\xb0"); });
	subjects.choose(ui.view.roomSubject.load(), false);
	subjects.onChoose = [this](int index) { ui.view.roomSubject.store(index); layPanel(); };
	addChildComponent(subjects);
	for (auto *part : std::initializer_list<juce::Component *>{&plan, &closer, &power, &keyed, &walls, &floor, &ceiling, &size, &furnish, &depth, &phase, &keys, &layouts, &instrument})
		if (part != nullptr)
			addAndMakeVisible(part);
	plan.onSelect = [this](int m) { select(m); };
	mode = std::make_unique<RoomModeWatcher>(ui.state, [this](bool heard, bool isKeyed)
	{
		for (auto *part : std::initializer_list<juce::Component *>{&keyed, &layouts, &walls, &floor, &ceiling, &size, &furnish})
			part->setEnabled(heard);
		for (auto *part : std::initializer_list<juce::Component *>{&depth, &phase, &keys})
			part->setEnabled(isKeyed);
		plan.setAlpha(heard ? 1.0f : 0.5f);
		if (distance)
			distance->setEnabled(instrument::input::external(module) || !isKeyed);
	});
	select(ui.view.mixPlace());
	ui.frames.add(this);
}

RoomPage::~RoomPage() { ui.frames.remove(this); }

void RoomPage::select(int m)
{
	if (m == module)
		return;
	module = m;
	if (instrument::place::isModule(m))
		instrument.setModule(m);
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
	pan = std::make_unique<ParamValue>(ui, prefix + "pan", ui::moduleColour(m), juce::Justification::centredRight);
	pan->textOf = [](double v)
	{
		const int degrees = juce::roundToInt(v * instrument::ROOM_PAN_AZIMUTH_DEGREES);
		return degrees == 0 ? juce::String("Straight ahead") : juce::String(std::abs(degrees)) + juce::String::fromUTF8("\xc2\xb0") + (degrees < 0 ? " left" : " right");
	};
	distance = std::make_unique<ParamValue>(ui, prefix + "distance", ui::moduleColour(m), juce::Justification::centredRight);
	distance->textOf = [](double v) { return juce::String(v, v < 10.0 ? 2 : 1) + " m"; };
	distance->setEnabled(instrument::input::external(m) || ui.state.getRawParameterValue(instrument::ROOM_KEY_ID)->load() < 0.5f);
	listens = std::make_unique<ListensPanel>(ui, m);
	curve = instrument::place::isModule(m) ? std::make_unique<RoomKeySettings>(ui, m) : nullptr;
	for (auto *part : std::initializer_list<juce::Component *>{pan.get(), distance.get(), listens.get(), curve.get()})
		if (part != nullptr)
			addAndMakeVisible(part);
	resized();
	repaint();
}

void RoomPage::frame(double)
{
	if (!isShowing())
		return;
	if (ui.processor.inputNames().changed(labels))
		repaint();
	select(ui.view.mixPlace());
}

void RoomPage::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	ui::drawPanelFrame(g, plan.getBounds().toFloat());
	ui::drawPanelFrame(g, panel.toFloat());
	const auto title = [&g](const juce::String &text, juce::Rectangle<int> where, juce::Colour colour)
	{
		g.setColour(colour);
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(text, where, juce::Justification::centredLeft);
	};
	title("Room", wallsTitle, gold());
	title("Key distance", keysTitle, gold());
	title(ui.processor.inputNames().label(module), placeTitle, ui::moduleInk(module));
	if (curve && curve->isVisible())
	{
		g.setFont(juce::FontOptions(ui::Typography{}.subtitle, juce::Font::bold));
		g.setColour(ui::moduleInk(module));
		g.drawText(ui.processor.inputNames().label(module), curveTitle, juce::Justification::centredLeft);
	}
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	if (!walls.isVisible())
		return;
	for (const auto &[text, menu] : {std::pair<const char *, const ParamMenu *>{"Walls", &walls}, {"Floor", &floor}, {"Ceiling", &ceiling}})
		g.drawText(text, menu->getBounds().withX(panel.getX() + 16).withWidth(60), juce::Justification::centredLeft);
}

void RoomPage::resized()
{
	auto area = getLocalBounds();
	panel = area.removeFromRight(PANEL);
	area.removeFromRight(GAP);
	plan.setBounds(area);
	closer.setBounds(area.removeFromBottom(RoomZoom::HEIGHT + 14).removeFromRight(RoomZoom::WIDTH + 14).withSize(RoomZoom::WIDTH, RoomZoom::HEIGHT));
	layPanel();
}

void RoomPage::layPanel()
{
	auto area = panel.reduced(16, 12);
	folded = area.getHeight() < ALL + 16;
	subjects.setVisible(folded);
	if (folded)
	{
		subjects.setBounds(area.removeFromTop(TITLE + 2));
		area.removeFromTop(8);
	}
	const int between = folded ? 0 : juce::jmin(BETWEEN, (area.getHeight() - ALL) / 2);
	const auto shows = [this](int subject) { return !folded || subjects.getChosen() == subject; };
	const auto place = [&](int subject, int height, std::initializer_list<juce::Component *> parts, void (RoomPage::*lay)(juce::Rectangle<int>))
	{
		for (auto *part : parts)
			if (part != nullptr)
				part->setVisible(shows(subject));
		(this->*lay)(shows(subject) ? area.removeFromTop(juce::jmin(height, area.getHeight())) : juce::Rectangle<int>());
		if (shows(subject))
			area.removeFromTop(between);
	};
	place(0, WALLS, {&power, &walls, &floor, &ceiling, &size, &furnish}, &RoomPage::layWalls);
	place(1, PLACE, {&instrument, pan.get(), distance.get(), listens.get()}, &RoomPage::layPlace);
	place(2, KEYS + (folded ? 60 : between), {&keyed, &layouts, &keys, &depth, &phase, curve.get()}, &RoomPage::layKeys);
	repaint();
}

void RoomPage::layWalls(juce::Rectangle<int> area)
{
	auto head = area.removeFromTop(TITLE);
	power.setBounds(head.removeFromRight(80));
	wallsTitle = head;
	auto dials = area.removeFromRight(180);
	size.setBounds(dials.removeFromLeft(90));
	furnish.setBounds(dials);
	area.removeFromLeft(62);
	for (auto *menu : {&walls, &floor, &ceiling})
	{
		area.removeFromTop(5);
		menu->setBounds(area.removeFromTop(PILL));
	}
}

void RoomPage::layPlace(juce::Rectangle<int> area)
{
	auto who = area.removeFromTop(TITLE);
	placeTitle = who.withWidth(juce::jmin(instrument::input::external(module) ? LEFT : NAME, who.getWidth()));
	if (!pan)
		return;
	pan->setBounds(who.removeFromRight(120));
	distance->setBounds(who.removeFromRight(120));
	instrument.setVisible(!who.isEmpty() && instrument::place::isModule(module));
	instrument.setBounds(who.withTrimmedLeft(NAME));
	listens->setBounds(area);
}

void RoomPage::layKeys(juce::Rectangle<int> area)
{
	auto head = area.removeFromTop(TITLE);
	keyed.setBounds(head.removeFromRight(keyed.preferredWidth()));
	keysTitle = head.removeFromLeft(LEFT);
	layouts.setBounds(head.withTrimmedRight(2 * GAP).withSizeKeepingCentre(juce::jmax(0, head.getWidth() - 2 * GAP), juce::jmin(TITLE, head.getHeight())));
	// What is the module's under the curves, what is the room's beside them.
	auto own = area.removeFromBottom(juce::jmin(RoomKeySettings::HEIGHT, area.getHeight()));
	curveTitle = own.removeFromLeft(own.isEmpty() ? 0 : 60).withTrimmedTop(18);
	if (curve)
		curve->setBounds(own);
	area.removeFromBottom(8);
	auto dials = area.removeFromRight(84);
	depth.setBounds(dials.removeFromTop(dials.getHeight() / 2));
	phase.setBounds(dials);
	area.removeFromRight(8);
	keys.setBounds(area.withSizeKeepingCentre(area.getWidth(), juce::jmin(area.getHeight(), 150)));
}
