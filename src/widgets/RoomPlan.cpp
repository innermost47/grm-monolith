// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "RoomPlan.h"
#include <cmath>
#include "../PluginProcessor.h"
#include "../core/DirectPathDesign.h"
#include "../core/ParameterRegistry.h"
#include "../core/RoomGeometry.h"
#include "../models/ui.hpp"

namespace
{
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float FLOOR_DB = -54.0f, SETTLES = 5.0f;
	constexpr double RINGS[] = {0.5, 1.0, 2.0, 5.0, 10.0, 20.0}; // m

	juce::String prefixOf(int module) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)); }
}

RoomPlan::RoomPlan(UiContext &context, bool isLarge) : ui(context), large(isLarge), size(context.state.getRawParameterValue("coup_room"))
{
	setName(large ? "Room plan" : "Room picture");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		sources.push_back({ui.state.getRawParameterValue(prefixOf(m) + "pan"), ui.state.getRawParameterValue(prefixOf(m) + "distance")});
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		places.push_back(std::make_unique<ModulePlace>(ui, m));
	ui.frames.add(this);
}

RoomPlan::~RoomPlan() { ui.frames.remove(this); }

void RoomPlan::measure()
{
	shownSize = size->load();
	const instrument::RoomGeometry room(shownSize);
	std::vector<juce::Point<float>> outline;
	constexpr int SIDES = 120;
	for (int i = 0; i < SIDES; ++i)
	{
		const double angle = 2.0 * instrument::PI * i / SIDES;
		const double r = ModulePlace::stretched(room.sourceDistanceLimit(angle) + instrument::ROOM_SOURCE_WALL_CLEARANCE);
		outline.push_back({static_cast<float>(r * std::sin(angle)), static_cast<float>(-r * std::cos(angle))});
	}
	const auto box = juce::Rectangle<float>::findAreaContainingPoints(outline.data(), static_cast<int>(outline.size()));
	const auto area = getLocalBounds().toFloat().reduced(large ? 34.0f : 8.0f);
	scale = juce::jmin(area.getWidth() / juce::jmax(0.1f, box.getWidth()), area.getHeight() / juce::jmax(0.1f, box.getHeight()));
	listener = area.getCentre() - box.getCentre() * scale;
	walls.clear();
	for (std::size_t i = 0; i < outline.size(); ++i)
		i == 0 ? walls.startNewSubPath(listener + outline[i] * scale) : walls.lineTo(listener + outline[i] * scale);
	walls.closeSubPath();
}

juce::Point<float> RoomPlan::at(double distance, double azimuth) const
{
	const auto r = static_cast<float>(ModulePlace::stretched(distance)) * scale;
	return listener + juce::Point<float>(r * static_cast<float>(std::sin(azimuth)), -r * static_cast<float>(std::cos(azimuth)));
}

juce::Point<float> RoomPlan::placeOf(int module) const
{
	const auto &place = *places[static_cast<std::size_t>(module)];
	return at(place.metres(), place.azimuth());
}

int RoomPlan::moduleAt(juce::Point<float> position) const
{
	int nearest = -1;
	float best = large ? 30.0f : 18.0f;
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
		if (const float d = placeOf(m).getDistanceFrom(position); d < best)
		{
			best = d;
			nearest = m;
		}
	return nearest;
}

void RoomPlan::frame(double elapsed)
{
	waited += elapsed;
	if (!isShowing() || waited < FRAME)
		return;
	const float fall = std::exp(-SETTLES * static_cast<float>(waited));
	waited = 0.0;
	bool changed = false;
	if (size->load() != shownSize)
	{
		measure();
		changed = true;
	}
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
	{
		auto &s = sources[static_cast<std::size_t>(m)];
		const float peak = juce::jmax(ui.processor.getModulePeakL(m), ui.processor.getModulePeakR(m));
		const float glow = juce::jmax(1.0f - juce::Decibels::gainToDecibels(peak, FLOOR_DB) / FLOOR_DB, s.glow * fall);
		changed |= std::abs(glow - s.glow) > 0.004f || s.pan->load() != s.shownPan || s.distance->load() != s.shownDistance;
		s.glow = glow;
		s.shownPan = s.pan->load();
		s.shownDistance = s.distance->load();
	}
	if (changed)
		repaint();
}

void RoomPlan::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	g.setColour(juce::Colour(p.obsidian));
	g.fillPath(walls);
	{
		juce::Graphics::ScopedSaveState saved(g);
		g.reduceClipRegion(walls);
		for (int m = 0; m < static_cast<int>(sources.size()); ++m)
		{
			const auto &s = sources[static_cast<std::size_t>(m)];
			const auto spot = placeOf(m);
			const float reach = (large ? 190.0f : 62.0f) * (0.5f + 0.5f * s.glow);
			g.setGradientFill(juce::ColourGradient(ui::moduleColour(m).withAlpha(0.12f + 0.45f * s.glow), spot, ui::moduleColour(m).withAlpha(0.0f), spot.translated(reach, 0.0f), true));
			g.fillEllipse(juce::Rectangle<float>(2.0f * reach, 2.0f * reach).withCentre(spot));
		}
		if (large)
			for (const double metres : RINGS)
			{
				const auto r = static_cast<float>(ModulePlace::stretched(metres)) * scale;
				g.setColour(juce::Colour(p.warmWhite).withAlpha(0.09f));
				g.drawEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(listener), 1.0f);
				g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.8f));
				g.setFont(juce::FontOptions(ui::Typography{}.regular));
				g.drawText(juce::String(metres, metres < 1.0 ? 1 : 0) + " m", juce::Rectangle<float>(50.0f, 18.0f).withCentre(listener.translated(0.0f, -r)), juce::Justification::centred);
			}
	}
	g.setColour(juce::Colour(p.gold).withAlpha(0.45f));
	g.strokePath(walls, juce::PathStrokeType(large ? 2.4f : 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
	const float head = large ? 15.0f : 8.0f;
	g.setColour(juce::Colour(p.warmWhite));
	g.fillEllipse(juce::Rectangle<float>(2.0f * head, 1.5f * head).withCentre(listener));
	juce::Path nose;
	nose.addTriangle(listener.translated(-0.35f * head, -0.6f * head), listener.translated(0.35f * head, -0.6f * head), listener.translated(0.0f, -1.15f * head));
	g.fillPath(nose);
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
	{
		const auto spot = placeOf(m);
		const float r = large ? 20.0f : 10.0f;
		g.setColour(ui::moduleColour(m));
		g.fillEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(spot));
		if (large && m == ui.view.module.load())
		{
			g.setColour(juce::Colour(p.warmWhite));
			g.drawEllipse(juce::Rectangle<float>(2.0f * r + 6.0f, 2.0f * r + 6.0f).withCentre(spot), 1.6f);
		}
		g.setColour(juce::Colour(p.obsidian));
		g.setFont(juce::FontOptions(large ? 16.0f : 11.0f, juce::Font::bold));
		g.drawText(juce::String(instrument::MODULE_NAMES[m]).substring(0, 1), juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(spot), juce::Justification::centred);
	}
}

void RoomPlan::mouseMove(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	setMouseCursor(m >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
	setTooltip(m < 0 ? juce::String() : places[static_cast<std::size_t>(m)]->text());
}

void RoomPlan::mouseDown(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	if (m < 0)
		return;
	if (e.mods.isPopupMenu())
		return places[static_cast<std::size_t>(m)]->learn(e.mods.isShiftDown(), this);
	ui.view.module.store(m);
	if (onSelect)
		onSelect(m);
	pulled = m;
	places[static_cast<std::size_t>(m)]->begin();
	repaint();
}

void RoomPlan::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled < 0 || e.getDistanceFromDragStart() < 2)
		return;
	const auto way = e.position - listener;
	places[static_cast<std::size_t>(pulled)]->move(std::atan2(static_cast<double>(way.x), static_cast<double>(-way.y)) / instrument::DirectPathDesign::azimuth(1.0),
													ModulePlace::metresOf(way.getDistanceFromOrigin() / scale));
}

void RoomPlan::mouseUp(const juce::MouseEvent &)
{
	if (pulled >= 0)
		places[static_cast<std::size_t>(std::exchange(pulled, -1))]->end();
}
