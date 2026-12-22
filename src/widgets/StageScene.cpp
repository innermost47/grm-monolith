// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "StageScene.h"
#include <cmath>
#include <numeric>
#include "../core/DirectPathDesign.h"
#include "../models/ui.hpp"
#include "../style/CharacterSketch.h"
#include "../style/Textures.h"

namespace
{
	constexpr float NEAR_FEET = 0.99f, FAR_FEET = 0.6f; // of the height, where they sit
	constexpr float NEAR_SIZE = 0.8f, FAR_SIZE = 0.36f, SHOULDERS = 0.6f; // of the height, how tall they are; how far apart, a share of it
}

StageScene::StageScene(UiContext &context) : ui(context)
{
	setName("Stage scene");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		places.push_back(std::make_unique<ModulePlace>(ui, m));
		players.push_back(std::make_unique<MusicianView>(ui, m));
		players.back()->setInterceptsMouseClicks(false, false); // the scene knows who is before whom
		addAndMakeVisible(*players.back());
	}
	ui.frames.add(this);
}

StageScene::~StageScene() { ui.frames.remove(this); }

double StageScene::depth(double metres) const { return juce::jlimit(0.0, 1.0, ModulePlace::stretched(metres) / ModulePlace::stretched(instrument::ROOM_SOURCE_DISTANCE_MAX)); }

juce::Point<float> StageScene::feet(double azimuth, double d) const
{
	const auto along = static_cast<float>(d);
	const float half = 0.5f * static_cast<float>(getWidth()) * (0.86f - 0.3f * along);
	return {0.5f * static_cast<float>(getWidth()) + half * static_cast<float>(std::sin(azimuth)), static_cast<float>(getHeight()) * (NEAR_FEET + (FAR_FEET - NEAR_FEET) * along)};
}

void StageScene::frame(double)
{
	if (!isShowing())
		return;
	std::vector<double> now;
	for (const auto &place : places)
	{
		now.push_back(place->azimuth());
		now.push_back(place->metres());
	}
	now.push_back(ui.state.getRawParameterValue("coup_room")->load());
	const int module = ui.view.module.load();
	if (now != shown)
	{
		shown = std::move(now);
		resized();
		repaint();
	}
	if (std::exchange(selected, module) != module)
		repaint();
}

void StageScene::resized()
{
	// Those who stand in the same direction are set side by side, as little as it takes to see them all.
	std::vector<int> across(places.size());
	std::iota(across.begin(), across.end(), 0);
	std::vector<float> x, tall;
	for (const auto &place : places)
	{
		const double d = depth(place->metres());
		x.push_back(feet(place->azimuth(), d).x);
		tall.push_back(static_cast<float>(getHeight()) * (NEAR_SIZE + (FAR_SIZE - NEAR_SIZE) * static_cast<float>(d)));
	}
	const float room = static_cast<float>(getWidth()), needed = SHOULDERS * std::accumulate(tall.begin(), tall.end(), 0.0f);
	if (needed > room)
		for (auto &one : tall)
			one *= room / needed;
	std::stable_sort(across.begin(), across.end(), [&x](int a, int b) { return x[static_cast<std::size_t>(a)] < x[static_cast<std::size_t>(b)]; });
	for (int pass = 0; pass < 24; ++pass)
		for (std::size_t i = 0; i < across.size(); ++i)
		{
			const auto self = static_cast<std::size_t>(across[i]);
			const float half = 0.5f * SHOULDERS * tall[self];
			x[self] = juce::jlimit(juce::jmin(half, 0.5f * room), juce::jmax(room - half, 0.5f * room), x[self]);
			if (i == 0)
				continue;
			const auto a = static_cast<std::size_t>(across[i - 1]), b = static_cast<std::size_t>(across[i]);
			if (const float lack = SHOULDERS * 0.5f * (tall[a] + tall[b]) - (x[b] - x[a]); lack > 0.0f)
			{
				x[a] -= 0.5f * lack;
				x[b] += 0.5f * lack;
			}
		}
	std::vector<int> order(places.size());
	std::iota(order.begin(), order.end(), 0);
	std::stable_sort(order.begin(), order.end(), [this](int a, int b) { return places[static_cast<std::size_t>(a)]->metres() > places[static_cast<std::size_t>(b)]->metres(); });
	for (const int m : order)
	{
		const auto &place = *places[static_cast<std::size_t>(m)];
		const auto i = static_cast<std::size_t>(m);
		const float foot = feet(place.azimuth(), depth(place.metres())).y;
		auto &player = *players[static_cast<std::size_t>(m)];
		player.setBounds(juce::Rectangle<float>(tall[i], tall[i]).withCentre({x[i], foot - 0.5f * tall[i]}).toNearestInt());
		player.toFront(false);
	}
}

void StageScene::paint(juce::Graphics &g)
{
	const auto &p = ui::palette();
	const auto area = getLocalBounds().toFloat();
	juce::Path frame;
	frame.addRoundedRectangle(area, ui::PANEL_CORNER);
	g.reduceClipRegion(frame);
	// The wall stands where the room ends straight ahead.
	const double end = instrument::RoomGeometry(ui.state.getRawParameterValue("coup_room")->load()).sourceDistanceLimit(0.0);
	const float line = feet(0.0, depth(end)).y - 0.05f * area.getHeight();
	g.setGradientFill(juce::ColourGradient(juce::Colour(p.charcoal), 0.0f, 0.0f, juce::Colour(p.obsidian), 0.0f, line, false));
	g.fillRect(area.withBottom(line));
	g.setGradientFill(juce::ColourGradient(juce::Colour(p.obsidian), 0.0f, line, juce::Colour(p.charcoalLight), 0.0f, area.getBottom(), false));
	g.fillRect(area.withTop(line));
	{
		juce::Graphics::ScopedSaveState saved(g);
		g.reduceClipRegion(area.withTop(line).toNearestInt());
		Textures::lay(g, Textures::getInstance().wood(), 1.0f);
	}
	g.setColour(juce::Colour(p.gold).withAlpha(0.4f));
	g.fillRect(area.withY(line).withHeight(1.6f));
	if (selected < 0)
		return;
	// The light on the chosen one.
	const auto place = players[static_cast<std::size_t>(selected)]->getBounds().toFloat();
	const float wide = place.getWidth();
	const auto pool = juce::Rectangle<float>(0.8f * wide, 0.2f * wide).withCentre({place.getCentreX(), place.getBottom() - 0.06f * wide});
	g.setColour(ui::moduleColour(selected).withAlpha(0.28f));
	g.fillEllipse(pool);
}

int StageScene::moduleAt(juce::Point<float> position) const
{
	for (int i = getNumChildComponents(); --i >= 0;)
		for (int m = 0; m < static_cast<int>(players.size()); ++m)
			if (getChildComponent(i) == players[static_cast<std::size_t>(m)].get() && CharacterSketch::bodyOf(players[static_cast<std::size_t>(m)]->getBounds().toFloat()).contains(position))
				return m;
	return -1;
}

void StageScene::mouseMove(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	setMouseCursor(m >= 0 ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
	setTooltip(m >= 0 ? places[static_cast<std::size_t>(m)]->text() : juce::String());
}

void StageScene::mouseDown(const juce::MouseEvent &e)
{
	const int m = moduleAt(e.position);
	if (m < 0)
		return;
	auto &place = *places[static_cast<std::size_t>(m)];
	if (e.mods.isPopupMenu())
		return place.learn(e.mods.isShiftDown(), this);
	ui.view.module.store(m);
	if (onSelect)
		onSelect(m);
	pulled = m;
	grip = feet(place.azimuth(), depth(place.metres())) - e.position;
	place.begin();
}

void StageScene::mouseDrag(const juce::MouseEvent &e)
{
	if (pulled < 0 || e.getDistanceFromDragStart() < 2)
		return;
	const auto at = e.position + grip;
	const double d = juce::jlimit(0.0, 1.0, static_cast<double>((at.y / static_cast<float>(getHeight()) - NEAR_FEET) / (FAR_FEET - NEAR_FEET)));
	const float half = feet(juce::MathConstants<double>::halfPi, d).x - feet(0.0, d).x;
	const double azimuth = std::asin(juce::jlimit(-1.0, 1.0, static_cast<double>((at.x - 0.5f * static_cast<float>(getWidth())) / juce::jmax(1.0f, half))));
	places[static_cast<std::size_t>(pulled)]->move(azimuth / instrument::DirectPathDesign::azimuth(1.0), ModulePlace::metresOf(d * ModulePlace::stretched(instrument::ROOM_SOURCE_DISTANCE_MAX)));
}

void StageScene::mouseUp(const juce::MouseEvent &)
{
	if (pulled >= 0)
		places[static_cast<std::size_t>(std::exchange(pulled, -1))]->end();
}
