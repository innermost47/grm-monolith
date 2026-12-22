// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StagePage.h"
#include "../PluginProcessor.h"
#include "../core/ParameterRegistry.h"
#include "../models/ui.hpp"
#include "ModuleDialogs.h"

namespace
{
	constexpr int GAP = 10, PANEL = 452, PILL = 38;
	juce::Colour gold() { return juce::Colour(ui::palette().gold); }
}

StagePage::StagePage(UiContext &context)
	: ui(context), scene(context), plan(context, true), seen("Seen as", {"Players", "Plan"}), power(context, instrument::ROOM_ON_ID, gold()), keyed(context, instrument::ROOM_KEY_ID, gold()), walls(context, "coup_walls", gold()),
	  floor(context, "coup_floor", gold()), ceiling(context, "coup_ceiling", gold()), size(context, "coup_room", gold()), furnish(context, "coup_furnish", gold()),
	  depth(context, instrument::ROOM_KEY_DEPTH_ID, gold()), phase(context, instrument::ROOM_KEY_PHASE_ID, gold()), keys(context.state)
{
	setName("Stage");
	power.setCaption("On");
	size.setCaption("Size");
	furnish.setCaption("Furnish");
	keyed.setCaption("Keys move the modules");
	keys.onEdit = [this] { ModuleDialogs::showRoomKeys(ui); };
	for (auto *part : std::initializer_list<juce::Component *>{&plan, &power, &keyed, &walls, &floor, &ceiling, &size, &furnish, &depth, &phase, &keys})
		addAndMakeVisible(part);
	plan.onSelect = scene.onSelect = [this](int m) { select(m); };
	addChildComponent(scene);
	addAndMakeVisible(seen);
	seen.onChoose = [this](int index)
	{
		ui.view.musicians.store(index == 0);
		showSeen();
	};
	seen.choose(ui.view.musicians.load() ? 0 : 1, false);
	showSeen();
	mode = std::make_unique<RoomModeWatcher>(ui.state, [this](bool heard, bool isKeyed)
	{
		for (auto *part : std::initializer_list<juce::Component *>{&keyed, &walls, &floor, &ceiling, &size, &furnish})
			part->setEnabled(heard);
		for (auto *part : std::initializer_list<juce::Component *>{&depth, &phase, &keys})
			part->setEnabled(isKeyed);
		plan.setAlpha(heard ? 1.0f : 0.5f);
		if (distance)
			distance->setEnabled(!isKeyed);
	});
	select(ui.view.module.load());
	ui.frames.add(this);
}

StagePage::~StagePage() { ui.frames.remove(this); }

void StagePage::showSeen()
{
	scene.setVisible(ui.view.musicians.load());
	plan.setVisible(!ui.view.musicians.load());
	repaint();
}

void StagePage::select(int m)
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
	for (auto *part : std::initializer_list<juce::Component *>{pan.get(), distance.get(), listens.get()})
		addAndMakeVisible(part);
	resized();
	repaint();
}

void StagePage::frame(double)
{
	if (!isShowing())
		return;
	select(ui.view.module.load());
	keys.updateNotes(ui.processor);
}

void StagePage::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	if (plan.isVisible())
		ui::drawPanelFrame(g, plan.getBounds().toFloat());
	ui::drawPanelFrame(g, panel.toFloat());
	const auto title = [&g](const juce::String &text, juce::Rectangle<int> where, juce::Colour colour)
	{
		g.setColour(colour);
		g.setFont(juce::FontOptions(17.0f, juce::Font::bold));
		g.drawText(text, where, juce::Justification::centredLeft);
	};
	title("Room", panel.reduced(16, 12).withHeight(34), gold());
	title("Key distance", keyed.getBounds().translated(0, -30).withHeight(28), gold());
	title(instrument::MODULE_NAMES[module], distance->getBounds().withX(panel.getX() + 16).withWidth(90), ui::moduleInk(module));
	g.setFont(juce::FontOptions(ui::Typography{}.regular));
	g.setColour(juce::Colour(p.mediumGrey));
	for (const auto &[text, menu] : {std::pair<const char *, const ParamMenu *>{"Walls", &walls}, {"Floor", &floor}, {"Ceiling", &ceiling}})
		g.drawText(text, menu->getBounds().withX(panel.getX() + 16).withWidth(60), juce::Justification::centredLeft);
}

void StagePage::resized()
{
	auto area = getLocalBounds();
	panel = area.removeFromRight(PANEL);
	area.removeFromRight(GAP);
	plan.setBounds(area);
	scene.setBounds(area);
	seen.setBounds(area.reduced(14).removeFromTop(38).removeFromLeft(190));
	auto inner = panel.reduced(16, 12);
	power.setBounds(inner.removeFromTop(34).removeFromRight(80));
	const bool tight = inner.getHeight() < 560;
	inner.removeFromTop(tight ? 2 : 10);
	auto surfaces = inner.removeFromTop(3 * PILL + 12);
	auto dials = surfaces.removeFromRight(180);
	size.setBounds(dials.removeFromLeft(90));
	furnish.setBounds(dials);
	surfaces.removeFromLeft(62);
	for (auto *menu : {&walls, &floor, &ceiling})
	{
		menu->setBounds(surfaces.removeFromTop(PILL));
		surfaces.removeFromTop(6);
	}
	inner.removeFromTop(tight ? 4 : 22);
	auto who = inner.removeFromTop(30);
	if (pan)
	{
		pan->setBounds(who.removeFromRight(120));
		distance->setBounds(who.removeFromRight(120));
	}
	inner.removeFromTop(4);
	if (listens)
		listens->setBounds(inner.removeFromTop(ListensPanel::heightFor(instrument::NUM_MODULES)));
	inner.removeFromTop(tight ? 30 : 54);
	auto row = inner.removeFromTop(30);
	keyed.setBounds(row);
	auto below = inner.removeFromTop(tight ? 76 : 100);
	auto turns = below.removeFromRight(170);
	depth.setBounds(turns.removeFromLeft(85));
	phase.setBounds(turns);
	below.removeFromRight(8);
	keys.setBounds(below.withSizeKeepingCentre(below.getWidth(), juce::jmin(below.getHeight(), 84)));
}
