// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/BodyDrawings.h"
#include <cmath>
#include "core/winds/MouthConstants.hpp"
#include "models/window/ui.hpp"
#include "style/bodies/HeadPlan.h"

using namespace sketch;

namespace
{
	constexpr float NECK = 322.0f, SHOULDERS = 378.0f; // between them the neck fades: nothing cuts it

	// The outline of the face and of the neck; what the lips and the jaw move is given with them.
	Path head(const HeadPlan &h)
	{
		const float low = 196.0f + h.gap, out = h.round;
		Path p;
		p.startNewSubPath(150.0f, 8.0f);
		p.cubicTo(112.0f, 30.0f, 108.0f, 62.0f, 104.0f, 84.0f);
		p.cubicTo(96.0f, 104.0f, 76.0f, 120.0f, 70.0f, 134.0f);
		p.cubicTo(68.0f, 146.0f, 84.0f, 149.0f, 98.0f, 148.0f);
		p.cubicTo(102.0f, 156.0f, 100.0f, 164.0f, 100.0f - out, 172.0f);
		p.cubicTo(88.0f - out, 178.0f, 88.0f - out, 190.0f, 102.0f - out, 192.0f);
		p.lineTo(124.0f, 190.0f);
		p.lineTo(124.0f, low + 4.0f);
		p.lineTo(104.0f - out, low);
		p.cubicTo(90.0f - out, low + 2.0f, 92.0f - out, low + 18.0f, 104.0f, low + 22.0f);
		p.cubicTo(98.0f, low + 36.0f, 100.0f, low + 56.0f, 122.0f, low + 64.0f + h.jaw * 0.4f);
		p.cubicTo(176.0f, low + 76.0f + h.jaw * 0.3f, 232.0f, 300.0f, 244.0f, SHOULDERS);
		p.lineTo(377.0f, SHOULDERS);
		p.cubicTo(372.0f, 300.0f, 404.0f, 250.0f, 408.0f, 170.0f);
		p.cubicTo(414.0f, 62.0f, 330.0f, 2.0f, 230.0f, 2.0f);
		p.cubicTo(196.0f, 0.0f, 168.0f, 0.0f, 150.0f, 8.0f);
		p.closeSubPath();
		return p;
	}

	Path nose()
	{
		Path p;
		p.startNewSubPath(86.0f, 140.0f);
		p.cubicTo(104.0f, 104.0f, 150.0f, 86.0f, 200.0f, 84.0f);
		p.cubicTo(262.0f, 84.0f, 300.0f, 100.0f, 318.0f, 140.0f);
		p.lineTo(328.0f, 180.0f);
		p.lineTo(312.0f, 168.0f);
		p.cubicTo(292.0f, 128.0f, 256.0f, 112.0f, 214.0f, 112.0f);
		p.cubicTo(160.0f, 114.0f, 120.0f, 134.0f, 100.0f, 146.0f);
		p.closeSubPath();
		return p;
	}

	Path tooth(Spot a, Spot b, Spot c) { return poly({a, b, c}, true); }
}

// A head cut in two, looking to the right: the air is as wide as the mouth of the engine leaves it.
void bodies::drawMouth(BodySketch &s)
{
	enum { Jaw, Tongue, Height, Lips, Larynx, Velum };
	const auto &colours = ui::palette();
	const HeadPlan h(s.pose);
	const auto put = [&](Path path, float width, float alpha, juce::Colour colour) { path.applyTransform(HeadPlan::onSheet()); width > 0.0f ? s.line(std::move(path), width, alpha, colour) : s.fill(std::move(path), alpha, colour); };
	const juce::Colour bone(colours.warmWhite), cave(colours.obsidian), skin(colours.steelGrey), flesh = s.pose.colour;

	const auto fading = [&](Path path, juce::Colour colour)
	{
		path.applyTransform(HeadPlan::onSheet());
		const juce::FillType ink(juce::ColourGradient(colour, 0.0f, NECK, colour.withAlpha(0.0f), 0.0f, SHOULDERS, false));
		s.fill(std::move(path), ink.transformed(HeadPlan::onSheet()));
	};
	const auto outline = head(h);
	Path edge;
	juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath(edge, outline);
	fading(outline, juce::Colour(colours.charcoalLight).withAlpha(0.55f));
	fading(edge, skin.withAlpha(0.55f));
	put(nose(), 0.0f, 0.85f, cave);
	auto air = h.roof(0.0f, 1.0f, [](float) { return 0.0f; });
	const auto floor = h.roof(0.985f, 0.0f, [&h](float u) { return h.width(u) + 2.0f; });
	air.insert(air.end(), floor.begin(), floor.end());
	air.push_back({96.0f - h.round, 196.0f + h.gap});
	air.push_back({96.0f - h.round, 190.0f});
	put(poly(air, true), 0.0f, 0.85f, cave);

	// The tongue, from its root to its tip; the floor under it goes with the jaw.
	auto tongue = h.roof(0.045f, 0.97f, [&h](float u) { return h.width(u); });
	const auto tip = tongue.front(), root = tongue.back();
	Path meat = poly(tongue);
	meat.lineTo(root.x - 34.0f, root.y + 6.0f);
	meat.cubicTo(236.0f, 292.0f, 190.0f, 262.0f + h.jaw * 0.6f, 146.0f, 238.0f + h.jaw);
	meat.cubicTo(136.0f, 232.0f + h.jaw, 134.0f, 222.0f + h.jaw * 0.8f, tip.x - 1.0f, tip.y + 7.0f);
	meat.closeSubPath();
	const juce::FillType ink(juce::ColourGradient(flesh, 130.0f, 0.0f, flesh.darker(0.55f), 330.0f, 0.0f, false));
	meat.applyTransform(HeadPlan::onSheet());
	s.fill(std::move(meat), ink.transformed(HeadPlan::onSheet()));

	// The roof: hard, then soft; the soft one hangs down when the nose is open.
	put(poly(h.roof(0.0f, 0.47f, [](float) { return 0.0f; })), 2.4f, 0.85f, bone);
	put(poly(h.palate()), 3.4f, 1.0f, flesh.brighter(0.35f));
	put(poly(h.roof(0.68f, 1.0f, [](float) { return 0.0f; })), 1.8f, 0.55f, skin);
	const float under = 196.0f + 22.0f + h.jaw * 0.8f;
	put(tooth({118.0f, 186.0f}, {130.0f, 184.0f}, {124.0f, 201.0f}), 0.0f, 0.95f, bone);
	put(tooth({118.0f, under}, {130.0f, under + 2.0f}, {123.0f, under - 15.0f}), 0.0f, 0.95f, bone);

	// The folds, seen from above as if one could: apart for a breath, beating for a voice.
	const float reach = 26.0f * std::exp2(s.pose.folds - 0.5f), apart = 1.5f + h.parted;
	for (const float side : {-1.0f, 1.0f})
		put(segment({302.0f + side * (reach + apart), h.folds}, {302.0f + side * apart, h.folds - 3.0f}), 2.8f, 1.0f, h.sings ? juce::Colour(colours.gold) : bone);

	for (const auto &puff : h.puffs())
		put(oval(puff.at.x, puff.at.y, 2.3f, 2.3f), 0.0f, puff.alpha, bone);

	const auto id = [](int organ) { return instrument::mouth::ORGANS[organ].id; };
	const auto on = [](Spot at) { return at.transformedBy(HeadPlan::onSheet()); };
	s.hold(on(h.under(h.top(), h.width(h.top()) + 26.0f)), id(Tongue), 60.0f, id(Height), -60.0f);
	s.hold(on({106.0f - h.round, 212.0f + h.gap}), id(Lips), 50.0f, id(Jaw), 60.0f);
	s.hold(on({292.0f, 104.0f}), "", 1.0f, id(Velum), 60.0f);
	s.hold(on({356.0f, h.folds}), "", 1.0f, id(Larynx), -60.0f);
}
