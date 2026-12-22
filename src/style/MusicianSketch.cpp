// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "MusicianSketch.h"
#include <cmath>
#include "BrushStroke.h"
#include "held/HeldDrawings.h"

namespace
{
	using Spot = juce::Point<float>;
	constexpr float CX = 220.0f;
}

const held::Drawing *held::find(ui::HeldInstrument instrument)
{
	for (const auto *d : {&longTube, &sideFlute, &endFlute, &lute, &fiddle, &zither, &drum, &frameDrum, &bell, &bars, &plate, &shaker})
		if (d->instrument == instrument)
			return d;
	return nullptr;
}

std::vector<Spot> MusicianSketch::curve(const std::vector<Spot> &p, bool closed)
{
	std::vector<Spot> out;
	const int n = static_cast<int>(p.size());
	if (n < 2)
		return p;
	const auto at = [&](int i) { return p[static_cast<std::size_t>(closed ? (i % n + n) % n : juce::jlimit(0, n - 1, i))]; };
	constexpr int STEPS = 14;
	for (int i = 0; i < (closed ? n : n - 1); ++i)
		for (int k = 0; k < STEPS; ++k)
		{
			// Catmull and Rom's curve: it goes through every point.
			const float t = static_cast<float>(k) / STEPS, t2 = t * t, t3 = t2 * t;
			out.push_back((at(i) * 2.0f + (at(i + 1) - at(i - 1)) * t + (at(i - 1) * 2.0f - at(i) * 5.0f + at(i + 1) * 4.0f - at(i + 2)) * t2 +
						   (at(i) * 3.0f - at(i - 1) - at(i + 1) * 3.0f + at(i + 2)) * t3) * 0.5f);
		}
	if (!closed)
		out.push_back(p.back());
	return out;
}

juce::Path MusicianSketch::blob(const std::vector<Spot> &through)
{
	juce::Path path;
	const auto line = curve(through, true);
	path.startNewSubPath(line.front());
	for (const auto &p : line)
		path.lineTo(p);
	path.closeSubPath();
	return path;
}

juce::Colour MusicianSketch::Brush::tint(float light) const
{
	const auto dark = base.interpolatedWith(juce::Colour(0xff14100C), 0.82f), pale = base.interpolatedWith(juce::Colour(0xffF6E8D8), 0.6f);
	return light < 0.5f ? dark.interpolatedWith(base, light * 2.0f) : base.interpolatedWith(pale, light * 2.0f - 1.0f);
}

void MusicianSketch::Brush::shape(const juce::Path &path, float light, float alpha)
{
	g.setColour(tint(light).withMultipliedAlpha(alpha));
	g.fillPath(path, place);
}

void MusicianSketch::Brush::shaded(const juce::Path &path, float top, float bottom)
{
	const auto box = path.getBoundsTransformed(place);
	g.setGradientFill(juce::ColourGradient(tint(top), box.getTopLeft(), tint(bottom), box.getBottomLeft().translated(box.getWidth() * 0.3f, 0.0f), false));
	g.fillPath(path, place);
}

void MusicianSketch::Brush::stroke(const std::vector<Spot> &through, float width, float light, float alpha)
{
	g.setColour(tint(light).withMultipliedAlpha(alpha));
	g.fillPath(BrushStroke::along(curve(through), width), place);
}

void MusicianSketch::Brush::ring(juce::Rectangle<float> oval, float width, float light, float alpha)
{
	juce::Path path;
	path.addEllipse(oval);
	g.setColour(tint(light).withMultipliedAlpha(alpha));
	g.strokePath(path, juce::PathStrokeType(width), place);
}

juce::AffineTransform MusicianSketch::placedIn(juce::Rectangle<float> area)
{
	return juce::RectanglePlacement(juce::RectanglePlacement::xMid | juce::RectanglePlacement::yBottom).getTransformToFit({0.0f, 0.0f, WIDTH, HEIGHT}, area);
}

void MusicianSketch::robe(Brush &brush) const
{
	const float breath = juce::jlimit(0.0f, 1.0f, pose.air) - 0.4f;
	const float wide = 12.0f * breath, rise = 7.0f * breath; // px of the sheet: the ribs open, the shoulders follow a little
	// The legs crossed under the cloth.
	brush.shaded(blob({{54.0f, 428.0f}, {82.0f, 382.0f}, {140.0f, 356.0f}, {220.0f, 350.0f}, {300.0f, 356.0f}, {358.0f, 382.0f}, {386.0f, 428.0f}, {350.0f, 456.0f}, {220.0f, 462.0f}, {90.0f, 456.0f}}), 0.42f, 0.12f);
	brush.stroke({{58.0f, 432.0f}, {84.0f, 385.0f}, {142.0f, 358.0f}, {190.0f, 372.0f}}, 5.0f);
	brush.stroke({{382.0f, 432.0f}, {356.0f, 385.0f}, {298.0f, 358.0f}, {250.0f, 372.0f}}, 5.0f);
	brush.stroke({{72.0f, 446.0f}, {150.0f, 420.0f}, {236.0f, 432.0f}, {300.0f, 458.0f}}, 5.0f, 0.7f);
	brush.stroke({{368.0f, 446.0f}, {306.0f, 418.0f}, {262.0f, 424.0f}}, 4.0f, 0.7f);
	brush.stroke({{104.0f, 400.0f}, {150.0f, 394.0f}, {186.0f, 404.0f}}, 3.0f, 0.55f, 0.8f);
	brush.stroke({{336.0f, 400.0f}, {290.0f, 394.0f}, {256.0f, 404.0f}}, 3.0f, 0.55f, 0.8f);
	brush.stroke({{90.0f, 456.0f}, {220.0f, 463.0f}, {350.0f, 456.0f}}, 4.0f, 0.6f);
	// The trunk.
	brush.shaded(blob({{CX, 184.0f - rise}, {264.0f, 196.0f - rise}, {298.0f + 0.5f * wide, 222.0f - rise}, {300.0f + wide, 280.0f}, {292.0f + 0.6f * wide, 330.0f}, {300.0f, 378.0f},
						{CX, 392.0f}, {140.0f, 378.0f}, {148.0f - 0.6f * wide, 330.0f}, {140.0f - wide, 280.0f}, {142.0f - 0.5f * wide, 222.0f - rise}, {176.0f, 196.0f - rise}}), 0.52f, 0.2f);
	// The collar, one side over the other, and the folds the chest pulls.
	brush.stroke({{188.0f, 184.0f - rise}, {206.0f, 226.0f - rise}, {250.0f + 0.3f * wide, 292.0f}, {262.0f, 348.0f}}, 7.0f, 0.9f);
	brush.stroke({{252.0f, 184.0f - rise}, {240.0f, 214.0f - rise}, {222.0f, 240.0f - 0.5f * rise}}, 6.0f, 0.9f);
	brush.stroke({{160.0f - 0.6f * wide, 236.0f - rise}, {166.0f - 0.8f * wide, 284.0f}, {158.0f, 340.0f}}, 3.5f, 0.35f);
	brush.stroke({{284.0f + 0.6f * wide, 240.0f - rise}, {280.0f + 0.8f * wide, 290.0f}, {286.0f, 344.0f}}, 3.5f, 0.35f);
	brush.stroke({{182.0f, 262.0f}, {200.0f, 306.0f}, {204.0f, 356.0f}}, 3.0f, 0.7f, 0.6f);
}

void MusicianSketch::face(Brush &brush) const
{
	// Bowed over what is played.
	brush.shaded(blob({{202.0f, 158.0f}, {238.0f, 158.0f}, {242.0f, 192.0f}, {222.0f, 206.0f}, {198.0f, 192.0f}}), 0.6f, 0.4f);
	brush.shaded(blob({{CX, 74.0f}, {250.0f, 88.0f}, {258.0f, 120.0f}, {246.0f, 152.0f}, {224.0f, 172.0f}, {204.0f, 162.0f}, {186.0f, 134.0f}, {184.0f, 104.0f}, {196.0f, 82.0f}}), 0.86f, 0.66f);
	// The hair, tied on top.
	brush.shape(blob({{182.0f, 122.0f}, {176.0f, 92.0f}, {194.0f, 66.0f}, {222.0f, 58.0f}, {252.0f, 68.0f}, {266.0f, 98.0f}, {260.0f, 130.0f}, {252.0f, 106.0f}, {232.0f, 90.0f}, {206.0f, 94.0f}, {190.0f, 108.0f}}), 0.14f);
	brush.shape(blob({{206.0f, 56.0f}, {212.0f, 36.0f}, {232.0f, 34.0f}, {240.0f, 52.0f}, {226.0f, 64.0f}}), 0.14f);
	for (const auto &lock : std::vector<std::vector<Spot>>{{{190.0f, 82.0f}, {214.0f, 68.0f}, {246.0f, 76.0f}}, {{184.0f, 100.0f}, {206.0f, 80.0f}, {240.0f, 82.0f}}, {{212.0f, 48.0f}, {224.0f, 40.0f}, {236.0f, 48.0f}}})
		brush.stroke(lock, 2.6f, 0.55f);
	brush.stroke({{182.0f, 116.0f}, {180.0f, 140.0f}, {188.0f, 158.0f}}, 3.0f, 0.2f);
	// Eyes shut, a brow over each, the nose, the lips.
	brush.stroke({{198.0f, 122.0f}, {206.0f, 127.0f}, {215.0f, 125.0f}}, 3.2f, 0.05f);
	brush.stroke({{230.0f, 125.0f}, {239.0f, 127.0f}, {247.0f, 121.0f}}, 3.2f, 0.05f);
	brush.stroke({{196.0f, 111.0f}, {206.0f, 107.0f}, {216.0f, 111.0f}}, 2.4f, 0.15f);
	brush.stroke({{230.0f, 111.0f}, {240.0f, 107.0f}, {249.0f, 110.0f}}, 2.4f, 0.15f);
	brush.stroke({{223.0f, 118.0f}, {226.0f, 134.0f}, {219.0f, 138.0f}}, 2.4f, 0.3f);
	if (pose.sings)
	{
		const float open = 2.0f + 8.0f * pose.energy;
		juce::Path mouth;
		mouth.addEllipse(juce::Rectangle<float>(15.0f, 2.0f * open).withCentre({223.0f, 151.0f}));
		brush.shape(mouth, 0.05f);
	}
	else
		brush.stroke({{213.0f, 150.0f}, {223.0f, 152.0f}, {233.0f, 149.0f}}, 3.2f, 0.18f);
}

void MusicianSketch::arm(Brush &brush, Spot shoulder, Spot elbow, Spot hand) const
{
	// A wide sleeve: narrow at the shoulder, falling open towards the wrist.
	const auto wrist = hand + (elbow - hand) * 0.2f;
	const auto way = wrist - elbow, side = Spot(-way.y, way.x) / juce::jmax(1.0f, way.getDistanceFromOrigin());
	const auto upper = elbow - shoulder, across = Spot(-upper.y, upper.x) / juce::jmax(1.0f, upper.getDistanceFromOrigin());
	const float turn = elbow.x < CX ? 1.0f : -1.0f;
	const auto fall = Spot(0.0f, 24.0f);
	const std::vector<Spot> outer{shoulder + across * (18.0f * turn), elbow + across * (24.0f * turn) + Spot(0.0f, 8.0f), wrist + side * (16.0f * turn) + fall};
	brush.shaded(blob({shoulder + across * (18.0f * turn), (shoulder + elbow) * 0.5f + across * (25.0f * turn), elbow + across * (22.0f * turn) + Spot(0.0f, 10.0f), wrist + side * (15.0f * turn) + fall,
					   wrist - side * (13.0f * turn), elbow - side * (20.0f * turn), (shoulder + elbow) * 0.5f - across * (20.0f * turn), shoulder - across * (20.0f * turn)}), 0.6f, 0.26f);
	brush.stroke(outer, 5.0f, 0.88f);
	brush.stroke({wrist - side * (13.0f * turn), wrist + side * (3.0f * turn) + fall * 0.4f, wrist + side * (15.0f * turn) + fall}, 4.5f, 0.92f);
	brush.stroke({shoulder - across * (10.0f * turn), (shoulder + elbow) * 0.5f, elbow + Spot(0.0f, 4.0f)}, 3.0f, 0.4f, 0.8f);
	// The hand, its fingers together.
	const auto reach = (hand - elbow) / juce::jmax(1.0f, (hand - elbow).getDistanceFromOrigin()), beside = Spot(-reach.y, reach.x);
	brush.shaded(blob({wrist + beside * 8.0f, hand + beside * 10.0f, hand + reach * 18.0f + beside * 5.0f, hand + reach * 21.0f - beside * 3.0f, hand - beside * 10.0f, wrist - beside * 8.0f}), 0.88f, 0.68f);
	for (const float finger : {-4.0f, 1.0f, 6.0f})
		brush.stroke({hand + beside * finger, hand + reach * 9.0f + beside * (finger * 0.9f), hand + reach * 18.0f + beside * (finger * 0.6f)}, 1.8f, 0.4f, 0.9f);
}

void MusicianSketch::paint(juce::Graphics &g, juce::Rectangle<float> area) const
{
	const auto place = placedIn(area);
	Brush brush(g, place, pose.colour);
	if (!pose.playing)
		g.beginTransparencyLayer(0.4f);
	// The ground answers what sounds.
	for (int i = 0; i < 3; ++i)
	{
		const float grow = static_cast<float>(i) * (10.0f + 10.0f * pose.energy);
		brush.ring(juce::Rectangle<float>(360.0f + 2.0f * grow, 48.0f + 0.4f * grow).withCentre({CX, 446.0f}), 1.4f, 0.7f, (0.5f - 0.13f * static_cast<float>(i)) * (0.5f + 0.5f * pose.energy));
	}
	{
		juce::Path halo;
		halo.addEllipse(juce::Rectangle<float>(184.0f, 184.0f).withCentre({CX, 118.0f}));
		g.setColour(juce::Colour(0xffC79A50).withAlpha(0.75f + 0.25f * pose.energy));
		g.strokePath(halo, juce::PathStrokeType(5.0f), place);
	}
	const auto *instrument = held::find(pose.held);
	const auto hands = instrument != nullptr ? instrument->hands(pose) : Hands{{112.0f, 372.0f}, {328.0f, 372.0f}, {112.0f, 300.0f}, {328.0f, 300.0f}};
	const float rise = 7.0f * (juce::jlimit(0.0f, 1.0f, pose.air) - 0.4f);
	robe(brush);
	face(brush);
	if (instrument != nullptr && !instrument->overArms)
		instrument->draw(brush, pose);
	arm(brush, {158.0f, 226.0f - rise}, hands.leftElbow, hands.left);
	arm(brush, {282.0f, 226.0f - rise}, hands.rightElbow, hands.right);
	if (instrument != nullptr && instrument->overArms)
		instrument->draw(brush, pose);
	if (!pose.playing)
		g.endTransparencyLayer();
}
