// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RoomPage.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../core/RoomKeyConstants.hpp"
#include "../models/ui.hpp"

namespace
{
	constexpr int GAP = 10, PANEL = 452, PILL = 38, TITLE = 34;
	constexpr int WALLS = TITLE + 3 * PILL + 14, PLACE = TITLE + ListensPanel::heightFor(instrument::NUM_MODULES), KEYS = TITLE + 176, BETWEEN = 34;
	constexpr int ALL = WALLS + PLACE + KEYS;
	juce::Colour gold() { return juce::Colour(ui::palette().gold); }
}

RoomPage::RoomPage(UiContext &context)
	: ui(context), plan(context, true), closer(plan), power(context, instrument::ROOM_ON_ID, gold()), keyed(context, instrument::ROOM_KEY_ID, gold()), walls(context, "coup_walls", gold()),
	  floor(context, "coup_floor", gold()), ceiling(context, "coup_ceiling", gold()), size(context, "coup_room", gold()), furnish(context, "coup_furnish", gold()),
	  depth(context, instrument::ROOM_KEY_DEPTH_ID, gold()), phase(context, instrument::ROOM_KEY_PHASE_ID, gold()), keys(context.state), subjects("Subjects", {"Walls", "Place", "Keys"})
{
	setName("Room");
	power.setCaption("On");
	size.setCaption("Size");
	furnish.setCaption("Furnish");
	keyed.setCaption("Keys move the modules");
	keys.onPick = [this](int m) { ui.view.module.store(m); select(m); };
	subjects.onChoose = [this](int) { layPanel(); };
	addChildComponent(subjects);
	for (auto *part : std::initializer_list<juce::Component *>{&plan, &closer, &power, &keyed, &walls, &floor, &ceiling, &size, &furnish, &depth, &phase, &keys})
		addAndMakeVisible(part);
	plan.onSelect = [this](int m) { select(m); };
	mode = std::make_unique<RoomModeWatcher>(ui.state, [this](bool heard, bool isKeyed)
	{
		for (auto *part : std::initializer_list<juce::Component *>{&keyed, &walls, &floor, &ceiling, &size, &furnish})
			part->setEnabled(heard);
		for (auto *part : std::initializer_list<juce::Component *>{&depth, &phase, &keys})
			part->setEnabled(isKeyed);
		if (curveWatch)
			curveWatch->sendInitialUpdate();
		plan.setAlpha(heard ? 1.0f : 0.5f);
		if (distance)
			distance->setEnabled(!isKeyed);
	});
	select(ui.view.module.load());
	ui.frames.add(this);
}

RoomPage::~RoomPage() { ui.frames.remove(this); }

void RoomPage::select(int m)
{
	if (m == module)
		return;
	module = m;
	const juce::String prefix(instrument::ParameterRegistry::modulePrefix(m));
	pan = std::make_unique<ParamValue>(ui, prefix + "pan", ui::moduleColour(m), juce::Justification::centredRight);
	pan->textOf = [](double v)
	{
		const int degrees = juce::roundToInt(v * instrument::ROOM_PAN_AZIMUTH_DEGREES);
		return degrees == 0 ? juce::String("Straight ahead") : juce::String(std::abs(degrees)) + juce::String::fromUTF8("\xc2\xb0") + (degrees < 0 ? " left" : " right");
	};
	distance = std::make_unique<ParamValue>(ui, prefix + "distance", ui::moduleColour(m), juce::Justification::centredRight);
	distance->textOf = [](double v) { return juce::String(v, v < 10.0 ? 2 : 1) + " m"; };
	distance->setEnabled(ui.state.getRawParameterValue(instrument::ROOM_KEY_ID)->load() < 0.5f);
	listens = std::make_unique<ListensPanel>(ui, m);
	curveWatch.reset();
	curve = std::make_unique<ParamMenu>(ui, prefix + instrument::roomkeys::CURVE_ID, ui::moduleColour(m));
	turn = std::make_unique<ParamKnob>(ui, prefix + instrument::roomkeys::PHASE_ID, ui::moduleColour(m));
	turn->setCaption("Its phase");
	turn->getSlider().setTooltip("Moves this module's zone along the keyboard, on top of the room's phase");
	curveWatch = std::make_unique<juce::ParameterAttachment>(*ui.state.getParameter(curve->getParameterId()), [this](float value)
	{
		curve->setEnabled(keys.isEnabled());
		turn->setEnabled(keys.isEnabled() && value < instrument::RoomKeyLowNear); // only a zone can move along the keyboard
	});
	curveWatch->sendInitialUpdate();
	for (auto *part : std::initializer_list<juce::Component *>{pan.get(), distance.get(), listens.get(), curve.get(), turn.get()})
		addAndMakeVisible(part);
	resized();
	repaint();
}

void RoomPage::frame(double)
{
	if (!isShowing())
		return;
	select(ui.view.module.load());
	keys.updateNotes(ui.processor);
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
	title(instrument::MODULE_NAMES[module], placeTitle, ui::moduleInk(module));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	g.drawText(juce::String(instrument::MODULE_NAMES[module]) + ", its curve", curveTitle, juce::Justification::centredLeft);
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
	place(1, PLACE, {pan.get(), distance.get(), listens.get()}, &RoomPage::layPlace);
	place(2, KEYS + (folded ? 60 : between), {&keyed, &keys, &depth, &phase, curve.get(), turn.get()}, &RoomPage::layKeys);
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
	placeTitle = who.withWidth(juce::jmin(90, who.getWidth()));
	if (!pan)
		return;
	pan->setBounds(who.removeFromRight(120));
	distance->setBounds(who.removeFromRight(120));
	listens->setBounds(area);
}

void RoomPage::layKeys(juce::Rectangle<int> area)
{
	auto head = area.removeFromTop(TITLE);
	keyed.setBounds(head.removeFromRight(230));
	keysTitle = head;
	auto dials = area.removeFromBottom(juce::jmin(84, area.getHeight()));
	area.removeFromBottom(8);
	keys.setBounds(area);
	depth.setBounds(dials.removeFromLeft(80));
	phase.setBounds(dials.removeFromLeft(80));
	dials.removeFromLeft(10);
	curveTitle = {};
	if (!curve)
		return;
	turn->setBounds(dials.removeFromRight(84));
	curveTitle = dials.removeFromTop(dials.isEmpty() ? 0 : 26);
	curve->setBounds(dials.removeFromTop(PILL).withTrimmedRight(4));
}
