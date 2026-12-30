// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/room/RoomPlan.h"
#include "core/mix/InputConstants.hpp"
#include <algorithm>
#include <cmath>
#include "PluginProcessor.h"
#include "core/room/DirectPathDesign.h"
#include "core/modules/ParameterRegistry.h"
#include "core/room/RoomGeometry.h"
#include "light/WellLight.h"
#include "models/window/ui.hpp"
#include "models/mix/FaderScale.hpp"
#include "style/BrushStroke.h"
#include "widgets/keys/Wheel.h"

namespace
{
	constexpr double FRAME = 1.0 / 60.0;
	constexpr float GLOW = 170.0f, SMALL_GLOW = 58.0f; // px, how far the light of a module falls on the floor
	constexpr float INPUT_SCALE = 0.73f, REST = 0.09f, LIGHT = 0.42f, RELEASE = 0.18f;
	constexpr float DROP = 20.0f, SMALL_DROP = 10.0f;
	// In the order they matter: the next ones come when there is room between the first.
	constexpr double RINGS[] = {1.0, 5.0, 20.0, 0.5, 2.0, 10.0, 0.25, 0.7, 1.5, 3.0, 7.0, 15.0, 30.0, 0.35, 0.6, 0.85, 1.2, 2.5, 4.0}; // m
	constexpr float RINGS_APART = 40.0f; // px
	constexpr double CLOSER = 1.36;		 // for a notch of the wheel
	constexpr double FLOOR_AHEAD = 1.0;	 // m kept in sight when the modules are framed
	constexpr float FRAMED = 46.0f;		 // px around them

	juce::String prefixOf(int module) { return juce::String(instrument::ParameterRegistry::modulePrefix(module)); }

	juce::String written(double metres)
	{
		if (metres < 1.0)
			return juce::String(juce::roundToInt(100.0 * metres)) + " cm";
		return juce::String(metres, metres == std::floor(metres) ? 0 : 1) + " m";
	}

	// What is looked at stays between the walls; what is smaller than the sheet stands in its middle.
	float within(float at, float from, float to, float half)
	{
		return to - from <= 2.0f * half ? 0.5f * (from + to) : juce::jlimit(from + half, to - half, at);
	}
}

RoomPlan::RoomPlan(UiContext &context, bool isLarge) : ui(context), large(isLarge), size(context.state.getRawParameterValue("coup_room"))
{
	setName(large ? "Room plan" : "Room picture");
	for (int i = 0; i < instrument::input::visible; ++i)
	{
		const auto m = instrument::input::placeAt(i);
		sources.push_back({ui.state.getRawParameterValue(prefixOf(m) + "pan"), ui.state.getRawParameterValue(prefixOf(m) + "distance")});
		places.push_back(std::make_unique<ModulePlace>(ui, m));
	}
	ui.frames.add(this);
}

RoomPlan::~RoomPlan() { ui.frames.remove(this); }

void RoomPlan::measure()
{
	shownSize = size->load();
	const instrument::RoomGeometry geometry(shownSize);
	outline.clear();
	constexpr int SIDES = 120;
	for (int i = 0; i < SIDES; ++i)
	{
		const double angle = 2.0 * instrument::PI * i / SIDES;
		const double r = ModulePlace::stretched(geometry.sourceDistanceLimit(angle) + instrument::ROOM_SOURCE_WALL_CLEARANCE);
		outline.push_back({static_cast<float>(r * std::sin(angle)), static_cast<float>(-r * std::cos(angle))});
	}
	room = juce::Rectangle<float>::findAreaContainingPoints(outline.data(), static_cast<int>(outline.size()));
	area = getLocalBounds().toFloat().reduced(large ? 34.0f : 8.0f);
	whole = juce::jmax(1.0f, juce::jmin(area.getWidth() / juce::jmax(0.1f, room.getWidth()), area.getHeight() / juce::jmax(0.1f, room.getHeight())));
	place();
}

void RoomPlan::place()
{
	const auto &framing = ui.view.room;
	shownZoom = framing.zoom.load();
	shownMiddle = {framing.x.load(), framing.y.load()};
	scale = whole * juce::jlimit(1.0f, instrument::RoomFraming::MOST, shownZoom);
	const juce::Point<float> centre(within(shownMiddle.x, room.getX(), room.getRight(), 0.5f * area.getWidth() / scale),
									within(shownMiddle.y, room.getY(), room.getBottom(), 0.5f * area.getHeight() / scale));
	listener = area.getCentre() - centre * scale;
	std::vector<juce::Point<float>> corners;
	corners.reserve(outline.size());
	for (const auto &corner : outline)
		corners.push_back(listener + corner * scale);
	traceWalls(corners);
}

void RoomPlan::traceWalls(const std::vector<juce::Point<float>> &corners)
{
	walls.clear();
	for (std::size_t i = 0; i < corners.size(); ++i)
		i == 0 ? walls.startNewSubPath(corners[i]) : walls.lineTo(corners[i]);
	walls.closeSubPath();
	// Its line is only drawn where it can be seen: closer, a wall is many times the sheet.
	const float width = large ? 5.0f : 3.2f;
	const auto seen = getLocalBounds().toFloat().expanded(60.0f);
	const std::size_t count = corners.size();
	const auto isSeen = [&](std::size_t i) { return juce::Rectangle<float>(corners[i], corners[(i + 1) % count]).expanded(1.0f).intersects(seen); };
	std::size_t away = 0;
	while (away < count && isSeen(away))
		++away;
	wallLine.clear();
	if (away == count)
	{
		wallLine = BrushStroke::around(walls, width);
		return;
	}
	juce::Path run;
	for (std::size_t k = 1; k <= count; ++k)
	{
		const std::size_t i = (away + k) % count;
		if (isSeen(i))
		{
			if (run.isEmpty())
				run.startNewSubPath(corners[i]);
			run.lineTo(corners[(i + 1) % count]);
		}
		else if (!run.isEmpty())
		{
			wallLine.addPath(BrushStroke::along(run, width));
			run.clear();
		}
	}
}

juce::Point<float> RoomPlan::at(double distance, double azimuth) const
{
	const auto r = static_cast<float>(ModulePlace::stretched(distance)) * scale;
	return listener + juce::Point<float>(r * static_cast<float>(std::sin(azimuth)), -r * static_cast<float>(std::cos(azimuth)));
}

juce::Point<float> RoomPlan::placeOf(int module) const
{
	const auto &source = *places[static_cast<std::size_t>(module)];
	if (module >= instrument::NUM_MODULES || module == pulled)
		return at(source.metres(), source.azimuth());
	const auto &s = sources[static_cast<std::size_t>(module)];
	const auto motion = [&](const char *id)
	{
		return ui.gestures.amount(prefixOf(module) + id).value_or(0.0f) / instrument::GesturePreview::SWING;
	};
	using Path = instrument::DirectPathDesign;
	const double pan = Path::movingPan(s.pan->load(), motion("pan"));
	const double metres = Path::movingDistance(s.distance->load(), motion("distance"));
	return at(Path::distance(instrument::RoomGeometry(size->load()), metres, pan), Path::azimuth(pan));
}

int RoomPlan::moduleAt(juce::Point<float> position) const
{
	int nearest = -1;
	float best = large ? 1.5f * DROP : 1.8f * SMALL_DROP;
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
		if (const float d = placeOf(m).getDistanceFrom(position); d < best)
		{
			best = d;
			nearest = m;
		}
	return nearest;
}

void RoomPlan::look(float zoomed, juce::Point<float> centre)
{
	auto &framing = ui.view.room;
	framing.zoom.store(juce::jlimit(1.0f, instrument::RoomFraming::MOST, zoomed));
	framing.x.store(centre.x);
	framing.y.store(centre.y);
	place();
	// What is kept is what is seen: a sheet pushed against a wall comes back at once.
	framing.x.store(middle().x);
	framing.y.store(middle().y);
	shownMiddle = middle();
	repaint();
}

void RoomPlan::zoom(float factor, juce::Point<float> around)
{
	const auto under = (around - listener) / scale;
	const float zoomed = juce::jlimit(1.0f, instrument::RoomFraming::MOST, ui.view.room.zoom.load() * factor);
	look(zoomed, under - (around - area.getCentre()) / (whole * zoomed));
}

void RoomPlan::zoom(float factor) { zoom(factor, area.contains(listener) ? listener : area.getCentre()); }
void RoomPlan::showWhole() { look(1.0f, {}); }

void RoomPlan::frameModules()
{
	std::vector<juce::Point<float>> seen{{}, {0.0f, -static_cast<float>(ModulePlace::stretched(FLOOR_AHEAD))}};
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
		seen.push_back((placeOf(m) - listener) / scale);
	const auto box = juce::Rectangle<float>::findAreaContainingPoints(seen.data(), static_cast<int>(seen.size()));
	const float margin = large ? FRAMED : 0.5f * FRAMED;
	look(juce::jmin((area.getWidth() - 2.0f * margin) / juce::jmax(0.1f, box.getWidth()), (area.getHeight() - 2.0f * margin) / juce::jmax(0.1f, box.getHeight())) / whole, box.getCentre());
}

void RoomPlan::frame(double elapsed)
{
	waited += elapsed;
	if (!isShowing() || waited < FRAME)
		return;
	const float decay = static_cast<float>(std::exp(-waited / RELEASE));
	waited = 0.0;
	bool changed = ui.processor.inputNames().changed(labels);
	if (size->load() != shownSize)
	{
		measure();
		changed = true;
	}
	if (const auto &framing = ui.view.room; framing.zoom.load() != shownZoom || framing.x.load() != shownMiddle.x || framing.y.load() != shownMiddle.y)
	{
		place();
		changed = true;
	}
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
	{
		auto &s = sources[static_cast<std::size_t>(m)];
		const auto spot = placeOf(m);
		changed |= std::exchange(s.last, spot) != spot;
		if (m < instrument::NUM_MODULES)
		{
			const bool lit = instrument::light::WellLight::moves(ui.light[m]);
			changed |= std::exchange(s.lit, lit) || lit;
			continue;
		}
		const int index = instrument::input::placeAt(m);
		const float peak = juce::jmax(ui.processor.getModulePeakL(index), ui.processor.getModulePeakR(index));
		const float level = juce::jmax(s.level * decay, static_cast<float>(instrument::FaderScale{}.shareOfGain(peak)));
		const float next = level < 0.001f ? 0.0f : level;
		changed |= std::exchange(s.level, next) != next;
	}
	if (changed)
		repaint();
}

void RoomPlan::paintRings(juce::Graphics &g) const
{
	const auto &p = ui::palette();
	const auto sheet = getLocalBounds().toFloat().reduced(26.0f, 14.0f);
	std::vector<float> drawn;
	for (const double metres : RINGS)
	{
		const auto r = static_cast<float>(ModulePlace::stretched(metres)) * scale;
		if (std::any_of(drawn.begin(), drawn.end(), [r](float other) { return std::abs(other - r) < RINGS_APART; }))
			continue;
		drawn.push_back(r);
		g.setColour(juce::Colour(p.warmWhite).withAlpha(0.09f));
		g.drawEllipse(juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(listener), 1.0f);
		// Its distance, ahead of the listener, or on the first side where it can be read.
		for (const float turn : {0.0f, 0.125f, -0.125f, 0.25f, -0.25f, 0.375f, -0.375f, 0.5f})
		{
			const float angle = turn * juce::MathConstants<float>::twoPi;
			const auto spot = listener + juce::Point<float>(std::sin(angle), -std::cos(angle)) * r;
			if (!sheet.contains(spot))
				continue;
			g.setColour(juce::Colour(p.mediumGrey).withAlpha(0.8f));
			g.setFont(juce::FontOptions(ui::Typography{}.regular));
			g.drawText(written(metres), juce::Rectangle<float>(56.0f, 18.0f).withCentre(spot), juce::Justification::centred);
			break;
		}
	}
}

void RoomPlan::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	if (!showsWhole()) // the floor goes past the sheet, whose corners are round
	{
		juce::Path sheet;
		sheet.addRoundedRectangle(getLocalBounds().toFloat(), large ? ui::PANEL_CORNER : 0.6f * ui::PANEL_CORNER);
		g.reduceClipRegion(sheet);
	}
	g.setColour(juce::Colour(p.obsidian));
	g.fillPath(walls);
	{
		juce::Graphics::ScopedSaveState saved(g);
		g.reduceClipRegion(walls);
		for (int m = 0; m < instrument::NUM_MODULES; ++m)
			instrument::light::WellLight(ui.light[m], juce::Colour(p.obsidian), ui::moduleColour(m)).paintGlow(g, placeOf(m), large ? GLOW : SMALL_GLOW);
		for (int m = instrument::NUM_MODULES; m < instrument::input::visible; ++m)
		{
			const auto colour = ui::moduleColour(instrument::input::placeAt(m));
			const float level = inputLevel(m - instrument::NUM_MODULES);
			instrument::light::WellLight::glow(g, placeOf(m), large ? GLOW : SMALL_GLOW, colour.withAlpha(REST + LIGHT * level));
		}
		if (large)
			paintRings(g);
	}
	g.setColour(juce::Colour(p.gold).withAlpha(0.45f));
	g.fillPath(wallLine);
	const float head = large ? 15.0f : 8.0f;
	g.setColour(juce::Colour(p.warmWhite));
	g.fillEllipse(juce::Rectangle<float>(2.0f * head, 1.5f * head).withCentre(listener));
	juce::Path nose;
	nose.addTriangle(listener.translated(-0.35f * head, -0.6f * head), listener.translated(0.35f * head, -0.6f * head), listener.translated(0.0f, -1.15f * head));
	g.fillPath(nose);
	for (int m = 0; m < static_cast<int>(sources.size()); ++m)
	{
		const auto spot = placeOf(m);
		const int pIndex = instrument::input::placeAt(m);
		const bool input = instrument::input::external(pIndex);
		const float r = (large ? DROP : SMALL_DROP) * (input ? INPUT_SCALE : 1.0f);
		g.setColour(ui::moduleColour(pIndex));
		if (input)
		{
			juce::Path marker;
			marker.addRoundedRectangle(juce::Rectangle<float>(1.65f * r, 1.65f * r).withCentre(spot), 0.36f * r);
			g.fillPath(marker, juce::AffineTransform::rotation(0.25f * juce::MathConstants<float>::pi, spot.x, spot.y));
		}
		else
			g.fillPath(BrushStroke::drop(spot, r, m));
		if (large && pIndex == ui.view.mixPlace())
		{
			g.setColour(juce::Colour(p.warmWhite));
			g.drawEllipse(juce::Rectangle<float>(2.0f * r + 6.0f, 2.0f * r + 6.0f).withCentre(spot), 1.6f);
		}
		g.setColour(juce::Colour(p.obsidian));
		g.setFont(juce::FontOptions(input ? (large ? 13.0f : 9.0f) : (large ? 16.0f : 11.0f), juce::Font::bold));
		g.drawText(input ? juce::String(m - instrument::NUM_MODULES + 1) : juce::String(instrument::MODULE_NAMES[m]).substring(0, 1), juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(spot), juce::Justification::centred);
		if (input && large && pIndex == ui.view.mixPlace())
		{
			const auto text = ui.processor.inputNames().label(pIndex);
			if (text == instrument::input::name(pIndex))
				continue;
			auto tag = juce::Rectangle<float>(88.0f, 16.0f).withCentre(spot.translated(0.0f, -r - 12.0f));
			g.setColour(ui::moduleInk(pIndex));
			g.drawText(text, tag.constrainedWithin(getLocalBounds().toFloat()), juce::Justification::centred, true);
		}
	}
}

void RoomPlan::mouseMove(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	setMouseCursor(m >= 0 ? juce::MouseCursor::DraggingHandCursor : showsWhole() ? juce::MouseCursor::NormalCursor : juce::MouseCursor::UpDownLeftRightResizeCursor);
	setTooltip(m >= 0 ? places[static_cast<std::size_t>(m)]->text() : juce::String("Wheel: closer or farther. A drag on the floor moves it. Double-click: the modules, or the whole room."));
}

void RoomPlan::mouseDown(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	held = middle();
	if (m < 0)
		return;
	if (e.mods.isPopupMenu())
		return places[static_cast<std::size_t>(m)]->learn(e.mods.isShiftDown(), this);
	const int p = instrument::input::placeAt(m);
	ui.view.choosePlace(p);
	if (onSelect)
		onSelect(p);
	pulled = m;
	places[static_cast<std::size_t>(m)]->begin();
	repaint();
}

void RoomPlan::mouseDrag(const juce::MouseEvent &e)
{
	if (e.getDistanceFromDragStart() < 2 || (pulled < 0 && (showsWhole() || e.mods.isPopupMenu())))
		return;
	if (pulled < 0)
		return look(ui.view.room.zoom.load(), held - (e.position - e.mouseDownPosition) / scale);
	const auto way = e.position - listener;
	places[static_cast<std::size_t>(pulled)]->move(std::atan2(static_cast<double>(way.x), static_cast<double>(-way.y)) / instrument::DirectPathDesign::azimuth(1.0),
													ModulePlace::metresOf(way.getDistanceFromOrigin() / scale));
}

void RoomPlan::mouseUp(const juce::MouseEvent &)
{
	if (pulled >= 0)
		places[static_cast<std::size_t>(std::exchange(pulled, -1))]->end();
}

void RoomPlan::mouseDoubleClick(const juce::MouseEvent &e)
{
	if (const int m = moduleAt(e.position); m >= 0)
		return places[static_cast<std::size_t>(m)]->reset();
	showsWhole() ? frameModules() : showWhole();
}

void RoomPlan::mouseWheelMove(const juce::MouseEvent &e, const juce::MouseWheelDetails &wheel)
{
	zoom(static_cast<float>(Wheel::closer(wheel.deltaY, CLOSER)), e.position);
}
