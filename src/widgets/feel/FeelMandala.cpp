// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "widgets/feel/FeelMandala.h"
#include <cmath>
#include "PluginProcessor.h"
#include "core/mix/InputConstants.hpp"
#include "core/modules/ParameterRegistry.h"
#include "models/sequencer/SongPlace.hpp"
#include "models/window/ui.hpp"
#include "widgets/feel/InputPetal.h"
#include "widgets/modules/ModulePetal.h"

namespace
{
	constexpr float FINEST = 2.0f;			  // of a screen: beyond, no eye sees the difference and each refresh pays for it
	constexpr float NOW = 4.6f, PEN = 4.4f, RING = 1.5f; // px
	constexpr float STRUCK = 2.5f, OLDEST = 1.6f;
	constexpr int BANDS = 24; // how closely the part that is drawn again follows the disc
	constexpr float TIED = 0.125f, KNOT = 0.35f, BEND = 0.25f; // of the disc: where a petal is held; of the way to the middle of the roots, and how the thread turns
	constexpr float THREAD = 2.4f, ROOTED = 3.4f, KNOTTED = 4.4f; // px
	constexpr float LEADS = 0.8f; // PetalLook::body: under it, somebody plays
}

FeelMandala::FeelMandala(UiContext &context) : ui(context), ties(context.state)
{
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		ties.add(juce::String(instrument::ParameterRegistry::modulePrefix(m)) + instrument::player::ID);
	setName("Feel mandala");
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		petals[static_cast<std::size_t>(PETAL_OF_MODULE[m])] = std::make_unique<ModulePetal>(ui, m);
	for (int i = 0; i < instrument::input::COUNT; ++i)
		petals[static_cast<std::size_t>(PETAL_OF_INPUT[i])] = std::make_unique<InputPetal>(ui, i);
	stale.fill(true);
	for (auto &petal : petals)
		petal->advance(0.0);
	ui.frames.add(this);
}

FeelMandala::~FeelMandala() { ui.frames.remove(this); }

std::optional<double> FeelMandala::placeInBar() const
{
	const auto &data = ui.processor.getSequencerData();
	const auto song = instrument::SongPlace::unpacked(data.songPlace.load());
	if (song.bar < 0)
		return std::nullopt;
	const double place = (song.beat + ui.beat.phase()) / juce::jmax(1, data.grid().numerator());
	return place - std::floor(place);
}

void FeelMandala::frame(double elapsed)
{
	if (!isShowing())
		return;
	std::array<float, PETALS> heights{};
	bool moved = false;
	for (int i = 0; i < PETALS; ++i)
	{
		const auto at = static_cast<std::size_t>(i);
		auto &petal = *petals[at];
		if (petal.advance(elapsed))
			moved = stale[at] = true;
		const auto colour = petal.look().colour;
		line.dress(i, {colour.getFloatRed(), colour.getFloatGreen(), colour.getFloatBlue()});
		if (petal.stroke())
			line.strike(i, *petal.stroke());
		else
			line.swell(i, petal.swelling());
		heights[at] = petal.look().now;
	}
	if (ties.moved())
	{
		players = instrument::PlayerLinks(ui.state).read();
		moved = true;
	}
	const auto &data = ui.processor.getSequencerData();
	const auto grid = data.grid();
	const double bar = grid.numerator() * instrument::SongPlace::beatQuarters(grid) * 60.0 / juce::jmax(1.0, static_cast<double>(data.displayedTempo()));
	if (line.advance(placeInBar(), bar, heights, elapsed))
		moved = turned = true;
	if (moved)
		for (const auto &band : disc)
			repaint(band);
}

void FeelMandala::resized()
{
	disc.clear();
	const float half = 0.5f * static_cast<float>(getWidth()), high = 2.0f * half / BANDS;
	for (int i = 0; i < BANDS; ++i)
	{
		const float top = high * static_cast<float>(i) - half, near = juce::jmax(0.0f, top, -top - high), wide = std::sqrt(juce::jmax(0.0f, half * half - near * near));
		disc.addWithoutMerging(juce::Rectangle<float>(half - wide, half + top, 2.0f * wide, high).getSmallestIntegerContainer().getIntersection(getLocalBounds()));
	}
	disc.consolidate();
}

juce::Point<float> FeelMandala::fromCentre(juce::Point<float> at) const { return (at - getLocalBounds().toFloat().getCentre()) * (2.0f / static_cast<float>(juce::jmax(1, getWidth()))); }

bool FeelMandala::hitTest(int x, int y) { return fromCentre({static_cast<float>(x), static_cast<float>(y)}).getDistanceFromOrigin() <= 1.0f; }

juce::String FeelMandala::getTooltip()
{
	const int petal = MandalaInlay::petalAt(fromCentre(getMouseXYRelative().toFloat()));
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
		if (PETAL_OF_MODULE[m] == petal)
			return ui.modules.nameOf(m) + ": from its edges to its axis, the energy it is given; outwards, how firm its strokes become. Filled up to now, its hearts by what is stored. Where the wood changes its tone, as written.";
	for (int i = 0; i < instrument::input::COUNT; ++i)
		if (PETAL_OF_INPUT[i] == petal)
			return ui.processor.inputNames().label(instrument::place::FIRST_INPUT + i) + ": from its edges to its axis, how loud it comes in; outwards, the effort Feel hears. Its four knobs shape it.";
	return "Once round is a bar, the first beat at the top: each stroke is written there, in the colour of who plays.";
}

void FeelMandala::bead(juce::Graphics &g, juce::Point<float> at, float radius, float alpha, bool ringed) const
{
	const auto disc = [&](float r) { return juce::Rectangle<float>(2.0f * r, 2.0f * r).withCentre(at); };
	if (ringed)
	{
		g.setColour(juce::Colour(ui::palette().obsidian).withAlpha(alpha));
		g.fillEllipse(disc(radius + RING));
	}
	g.setColour(juce::Colour(ui::palette().warmWhite).withAlpha(alpha));
	g.fillEllipse(disc(radius));
}

void FeelMandala::drawBeads(juce::Graphics &g, int index) const
{
	const auto &petal = *petals[static_cast<std::size_t>(index)];
	const auto &look = petal.look();
	const auto centre = getLocalBounds().toFloat().getCentre();
	const float half = 0.5f * static_cast<float>(getWidth()), small = juce::jmin(1.0f, half / 200.0f);
	const auto pair = [&](float place, float radius, float alpha, bool ringed)
	{
		for (const int side : {-1, 1})
			bead(g, centre + MandalaInlay::placeOf(index, place, look.outline.at(place), side) * half, small * radius, alpha, ringed);
	};
	if (look.body < LEADS)
		for (const auto &one : petal.struck())
			if (one.age >= 0.0)
			{
				const float left = 1.0f - static_cast<float>(one.age / petal.beadLife());
				pair(one.place, OLDEST + (STRUCK - OLDEST) * left, 0.7f * left, false);
			}
	if (petal.alive())
		pair(petal.place(), NOW, look.awake, true);
}

void FeelMandala::drawTies(juce::Graphics &g) const
{
	const auto centre = getLocalBounds().toFloat().getCentre();
	const float half = 0.5f * static_cast<float>(getWidth()), size = juce::jmin(1.0f, half / 300.0f);
	for (int m = 0; m < instrument::NUM_MODULES; ++m)
	{
		const unsigned hands = players.handsOf(m);
		if (!players.shares(m) || (hands & ((1u << m) - 1u)) != 0) // once for each musician
			continue;
		std::vector<juce::Point<float>> roots;
		juce::Point<float> knot;
		for (int other = m; other < instrument::NUM_MODULES; ++other)
			if ((hands >> other & 1u) != 0)
			{
				roots.push_back(juce::Point<float>().getPointOnCircumference(half * MandalaInlay::DISC * TIED, MandalaInlay::axis(PETAL_OF_MODULE[other])));
				knot += roots.back();
			}
		knot *= KNOT / static_cast<float>(roots.size());
		juce::Path thread;
		for (const auto &root : roots)
		{
			thread.startNewSubPath(root);
			thread.quadraticTo(root * BEND, knot);
		}
		thread.applyTransform(juce::AffineTransform::translation(centre));
		const juce::PathStrokeType under((THREAD + 2.0f * RING) * size, juce::PathStrokeType::curved, juce::PathStrokeType::rounded), over(THREAD * size, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
		g.setColour(juce::Colour(ui::palette().obsidian));
		g.strokePath(thread, under);
		g.setColour(juce::Colour(ui::palette().gold));
		g.strokePath(thread, over);
		for (const auto &root : roots)
			bead(g, centre + root, size * ROOTED, 1.0f, true);
		bead(g, centre + knot, size * KNOTTED, 1.0f, true);
	}
}

void FeelMandala::paint(juce::Graphics &g)
{
	const float screen = g.getInternalContext().getPhysicalPixelScaleFactor(), scale = juce::jmin(FINEST, screen);
	if (inlay.make(juce::roundToInt(scale * static_cast<float>(getWidth())), scale, Inlay::worn(juce::Colour(ui::palette().gold))))
	{
		stale.fill(true);
		turned = true;
	}
	for (int i = 0; i < PETALS; ++i)
	{
		const auto at = static_cast<std::size_t>(i);
		if (std::exchange(stale[at], false))
			inlay.paint(i, petals[at]->look());
	}
	if (std::exchange(turned, false))
		inlay.border(line);
	g.setOpacity(1.0f);
	g.drawImage(inlay.image(), getLocalBounds().toFloat());
	drawTies(g);
	for (int i = 0; i < PETALS; ++i)
		drawBeads(g, i);
	if (const auto pen = line.pen())
	{
		const auto &points = line.points();
		const float reach = points[static_cast<std::size_t>(*pen * points.size()) % points.size()].reach, half = 0.5f * static_cast<float>(getWidth());
		bead(g, getLocalBounds().toFloat().getCentre().getPointOnCircumference(reach * half, MandalaInlay::TURN * static_cast<float>(*pen)), juce::jmin(1.0f, half / 200.0f) * PEN, 1.0f, true);
	}
}
