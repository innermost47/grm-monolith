// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "BodySketch.h"
#include "../models/MaterialId.hpp"
#include "../models/ModuleGeom.hpp"
#include "../models/ui.hpp"
#include "bodies/BodyDrawings.h"

using namespace sketch;

namespace
{
	using Family = BodySketch::Family;
	struct Matter
	{
		std::uint32_t colour;
		Family family;
	};

	// A column of air is not heard through what its walls are made of: it wears the colour of its module.
	Matter matterOf(const ui::BodyPose &pose)
	{
		using namespace instrument;
		if (isAirColumn(pose.geom))
			return {pose.colour.getARGB(), Family::Plain};
		switch (pose.material)
		{
		case MATERIAL_STEEL: return {0xff9AA5AB, Family::Metal};
		case MATERIAL_BRASS: return {0xffC9A444, Family::Metal};
		case MATERIAL_BELL_BRONZE: return {0xffB07F45, Family::Metal};
		case MATERIAL_ALUMINIUM: return {0xffC2C8CB, Family::Metal};
		case MATERIAL_GLASS: return {0xffA9CFCC, Family::Glass};
		case MATERIAL_ROSEWOOD: return {0xff7A4730, Family::Wood};
		case MATERIAL_SPRUCE: return {0xffCDA56A, Family::Wood};
		case MATERIAL_MYLAR: return {0xffC4CBCF, Family::Glass};
		case MATERIAL_GOATSKIN: return {0xffCFB58F, Family::Skin};
		default: return {0xffD8D2C6, Family::Plain};
		}
	}

	struct Drawing
	{
		int geom;
		void (*draw)(BodySketch &);
	};
	using namespace instrument;
	constexpr Drawing DRAWINGS[] = {{GEOM_STRING, bodies::drawString}, {GEOM_BAR, bodies::drawBar}, {GEOM_MEMBRANE, bodies::drawMembrane},
									{GEOM_BELL, bodies::drawBell}, {GEOM_PLATE, bodies::drawPlate}, {GEOM_OPEN_TUBE, bodies::drawTube},
									{GEOM_CLOSED_TUBE, bodies::drawTube}, {GEOM_CONE, bodies::drawTube}, {GEOM_VOCAL_TRACT, bodies::drawMouth}};
}

BodySketch::BodySketch(const ui::BodyPose &shown) : pose(shown), matter(matterOf(shown).colour), family(matterOf(shown).family)
{
	for (const auto &d : DRAWINGS)
		if (d.geom == pose.geom)
		{
			d.draw(*this);
			return;
		}
	line(segment({95.0f, CY}, {175.0f, CY}), 3.0f, 0.4f, juce::Colour(ui::palette().mutedSteel)); // no body
}

juce::AffineTransform BodySketch::placedIn(juce::Rectangle<float> area)
{
	return juce::RectanglePlacement(juce::RectanglePlacement::centred).getTransformToFit({0.0f, 0.0f, WIDTH, HEIGHT}, area);
}

void BodySketch::paint(juce::Graphics &g, juce::Rectangle<float> area) const
{
	const auto place = placedIn(area);
	const float scale = place.getScaleFactor();
	for (const auto &stroke : strokes)
	{
		g.setColour(stroke.colour);
		if (stroke.width <= 0.0f)
			g.fillPath(stroke.path, place);
		else
			g.strokePath(stroke.path, juce::PathStrokeType(stroke.width / juce::jmax(1.0f, scale * 0.7f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded), place);
	}
}

void BodySketch::grain(const std::function<Path(float)> &across)
{
	if (family == Family::Wood)
		for (float v : {-0.55f, -0.1f, 0.35f, 0.7f})
			line(across(v), 1.0f, 0.45f, SHADE);
	if (family == Family::Skin)
		for (float v : {-0.5f, 0.4f})
			line(across(v), 1.0f, 0.3f, juce::Colour(0xff5A4630));
	if (family == Family::Metal)
	{
		line(across(-0.55f), 2.0f, 0.55f, juce::Colours::white);
		line(across(0.7f), 1.5f, 0.4f, juce::Colours::black);
	}
	if (family == Family::Glass)
	{
		line(across(-0.7f), 2.0f, 0.8f, juce::Colours::white);
		line(across(0.55f), 1.0f, 0.6f, juce::Colours::white);
	}
}

void BodySketch::hold(Spot at, const char *across, float acrossSpan, const char *along, float alongSpan)
{
	handles.push_back({at, across, along, acrossSpan, alongSpan});
}

// Where the sound is listened to: an ear on its thread.
void BodySketch::ear(float x, float y, float to, float span)
{
	line(segment({x, y < to ? y + 13.0f : y - 13.0f}, {x, to}), 1.2f, 0.4f, BONE);
	Path shape;
	shape.startNewSubPath(x - 5.0f, y + 7.0f);
	shape.cubicTo(x - 13.0f, y - 9.0f, x + 9.0f, y - 14.0f, x + 6.0f, y - 2.0f);
	shape.cubicTo(x + 4.0f, y + 3.0f, x + 1.0f, y + 3.0f, x, y + 9.0f);
	shape.startNewSubPath(x - 3.0f, y - 1.0f);
	shape.cubicTo(x - 2.0f, y - 6.0f, x + 3.0f, y - 5.0f, x + 2.0f, y - 1.0f);
	line(shape, 1.8f, 0.95f, BONE);
	hold({x + 12.0f, y}, "pickup", span, "", 1.0f);
}
