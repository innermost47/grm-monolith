// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "InstrumentDrawing.h"
#include <cmath>
#include "../../core/BodyConstants.hpp"
#include "../../models/ui.hpp"
#include "../Textures.h"
#include "BodyDrawings.h"

using namespace sketch;

namespace
{
	const juce::Colour GOURD(0xff9A6536), CASE(0xff5C3524), BRASS(0xffC9A444), PLAIN_STEEL(0xff9AA5AB), DARK_WOOD(0xff4A2A1C);
	constexpr float FREE = 0.92f;				 // of the table: the rest is glued on its rim
	constexpr float NUT_TRAVEL = 40.0f;			 // px the end of the strings moves over the knob
	constexpr float PEG = 22.0f;				 // px it comes out by over the knob
	constexpr float LEVER = 60.0f;				 // px of the pulls that would be too short to be fine
	constexpr float FOLD = 22.0f;				 // px of skin pulled down over the rim, at the end of the knob
	constexpr float FOOT = 5.0f;				 // px, height of the feet of a bridge
	constexpr float RISE = 24.0f, LIFT = 6.0f;	 // px, of the highest arch, and of the table when it moves

	juce::Colour woodOf(int wood)
	{
		using namespace instrument;
		switch (wood)
		{
		case TableWoods::Teak: return juce::Colour(0xffA06B3A);
		case TableWoods::Spruce: return juce::Colour(0xffD6AE70);
		case TableWoods::RedCedar: return juce::Colour(0xffA85F3A);
		case TableWoods::Paulownia: return juce::Colour(0xffCFB184);
		case TableWoods::Goatskin: return juce::Colour(0xffD9C6A2);
		default: return juce::Colour(0xff8E4F30); // tun
		}
	}

	float between(float low, float high, float share) { return low + (high - low) * juce::jlimit(0.0f, 1.0f, share); }
}

void bodies::drawInstrument(BodySketch &s) { InstrumentDrawing drawn(s); }

InstrumentDrawing::InstrumentDrawing(BodySketch &sheet)
	: s(sheet), t(sheet.pose.table), plan(InstrumentPlan::of(t.kind)), wood(woodOf(t.wood)), bowl(plan.boxed ? CASE : GOURD),
	  skin(instrument::body::SHAPES[t.kind].skin)
{
	using Layout = BodySketch::Layout;
	const float size = s.pose.size;
	const auto widths = [&](float shrink) { return shrink * between(plan.small, plan.large, t.width); };
	Spot middle;
	float end = 0.0f; // of the strings, from the middle of the table
	switch (s.layout)
	{
	case Layout::Tall:
		unit = widths(1.0f);
		middle = {CX, 256.0f - plan.tail() * unit};
		end = middle.y - between(60.0f, 60.0f - NUT_TRAVEL, size);
		rim = {CX, 308.0f};
		deepest = 84.0f;
		break;
	case Layout::Pair:
		unit = widths(0.64f);
		middle = {64.0f, 210.0f - plan.tail() * unit};
		end = middle.y - between(20.0f + NUT_TRAVEL, 20.0f, size);
		rim = {204.0f, 104.0f};
		deepest = 100.0f;
		break;
	case Layout::Lying:
		unit = widths(0.8f);
		middle = {12.0f + plan.tail() * unit, CY};
		end = between(252.0f - NUT_TRAVEL, 252.0f, size) - middle.x;
		break;
	}
	cut = s.layout != Layout::Lying;
	if (plan.neck <= 0.0f) // a box as long as its strings
	{
		stretch = between(0.72f, 1.0f, size);
		end = -plan.shoulder.y * unit * stretch - 9.0f;
	}
	turned = (cut ? juce::AffineTransform() : juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi)).translated(middle);
	nut = -end;
	const float low = 0.72f * plan.length * unit, usual = -static_cast<float>(instrument::body::SHAPES[t.kind].bridge.seat / (0.5 * instrument::body::SHAPES[t.kind].width)) * unit;
	seat = usual - (2.0f * t.seat - 1.0f) * low;
	above();
	if (cut)
		through();
}

juce::FillType InstrumentDrawing::shaded(juce::Colour light, Spot from, juce::Colour dark, Spot to, bool round) const
{
	return juce::ColourGradient(light, put(from), dark, put(to), round);
}

void InstrumentDrawing::pull(Spot at, Spot way, const char *knob)
{
	s.pull(put(at), put(way) - put(Spot()), knob);
}

float InstrumentDrawing::swayAt(float along, float reach) const
{
	const float first = sway(s.pose, beat(s.pose) * 0.8f), third = sway(s.pose, beat(s.pose) * 1.3f);
	return s.pose.energy * reach * (std::sin(HALF_TURN * along) * first + 0.3f * std::sin(3.0f * HALF_TURN * along) * third);
}

void InstrumentDrawing::above()
{
	auto shade = plan.outline(unit);
	shade.applyTransform(juce::AffineTransform::scale(1.0f, stretch).translated(3.0f, 5.0f));
	s.fill(put(shade), 0.35f, juce::Colours::black);
	if (plan.neck > 0.0f)
		neck();
	table();
	strings();
	bridge();
	hands();
}

void InstrumentDrawing::neck()
{
	const float foot = plan.shoulder.y * unit + 8.0f, wide = plan.neck * unit, thin = plan.nut * unit, head = nut - 15.0f;
	const auto colour = skin ? PLAIN_STEEL : DARK_WOOD;
	const auto halfAt = [&](float y) { return wide + (thin - wide) * juce::jlimit(0.0f, 1.0f, (y - foot) / (nut - foot)); };
	s.fill(put(poly({{-wide, foot}, {-thin, nut}, {-thin * 0.8f, head}, {thin * 0.8f, head}, {thin, nut}, {wide, foot}}, true)),
		   shaded(colour.brighter(0.35f), {-0.3f * wide, 0.0f}, colour.darker(0.45f), {wide * 1.1f, 0.0f}, false));
	for (float side : {-1.0f, 1.0f})
		s.line(put(segment({side * wide, foot}, {side * thin, nut})), 1.2f, 0.55f, BONE);
	for (int n = 1; n <= plan.frets; ++n)
	{
		const float y = seat + (nut - seat) * std::exp2(-static_cast<float>(n) / 12.0f);
		if (y > foot - 10.0f)
			break;
		const float half = halfAt(y) * (plan.arched ? 1.12f : 1.0f);
		Path fret;
		fret.startNewSubPath(-half, y);
		fret.quadraticTo(0.0f, y - (plan.arched ? 4.0f : 0.0f), half, y);
		s.line(put(fret), plan.arched ? 2.0f : 1.3f, 0.85f, plan.arched ? BRASS : PLAIN_STEEL);
	}
	// The pegs, and the one that tightens the string.
	for (float side : {-1.0f, 1.0f})
		for (float y : {nut - 5.0f, nut - 11.0f})
			if (side < 0.0f || y < nut - 6.0f)
				s.line(put(segment({side * thin * 0.8f, y}, {side * (thin + 6.0f), y})), 3.0f, 0.9f, BONE);
	const float out = thin + 5.0f + PEG * s.pose.tension;
	s.line(put(segment({thin * 0.8f, nut - 5.0f}, {out, nut - 5.0f})), 3.0f, 0.9f, BONE);
	pull({out, nut - 5.0f}, {PEG, 0.0f}, "tension");
}

void InstrumentDrawing::table()
{
	const auto along = juce::AffineTransform::scale(1.0f, stretch);
	auto edge = plan.outline(unit), inside = plan.outline(unit * 0.93f);
	edge.applyTransform(along);
	inside.applyTransform(along);
	s.fill(put(edge), shaded(wood.brighter(0.3f), {-0.35f * unit, -0.4f * unit}, wood.darker(0.4f), {0.95f * unit, 1.1f * unit}, true));
	if (!skin)
		s.fill(put(edge), juce::FillType(Textures::getInstance().wood(), juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi).scaled(0.45f).followedBy(turned)));
	const auto swings = juce::Rectangle<float>(2.0f * FREE * unit, 2.0f * FREE * unit * plan.length * stretch).withCentre({});
	if (t.relief.isValid())
	{
		const auto side = static_cast<float>(t.relief.getWidth());
		const auto over = juce::AffineTransform::scale(swings.getWidth() / side, swings.getHeight() / side).translated(swings.getPosition()).followedBy(turned);
		s.fill(put(oval(0.0f, 0.0f, 0.5f * swings.getWidth(), 0.5f * swings.getHeight())), juce::FillType(t.relief, over));
	}
	s.line(put(inside), 1.1f, 0.5f, BONE); // the inlay along the rim
	s.line(put(edge), 4.0f, 1.0f, bowl.darker(0.35f));
	s.line(put(edge), 1.8f, 1.0f);
	if (t.hole > 0.0f)
	{
		const float r = static_cast<float>(instrument::body::WIDEST_HOLE) * t.hole * unit * juce::jmin(1.0f, plan.length);
		const Spot at(0.0f, plan.opening * unit * stretch);
		s.fill(put(oval(at.x, at.y, r, r)), 0.88f, juce::Colour(0xff120B08));
		s.line(put(oval(at.x, at.y, r + 2.5f, r + 2.5f)), 1.2f, 0.7f, BONE);
		s.line(put(oval(at.x, at.y, r + 5.0f, r + 5.0f)), 1.0f, 0.4f, BONE);
	}
	const float open = static_cast<float>(instrument::body::WIDEST_HOLE) * unit * juce::jmin(1.0f, plan.length);
	pull({-open * t.hole * 0.7f - 4.0f, plan.opening * unit * stretch - open * t.hole * 0.7f}, {-juce::jmax(LEVER, open), 0.0f}, instrument::body::HOLE_ID);
	const float shrink = unit / between(plan.small, plan.large, t.width);
	pull({unit, 0.14f * unit}, {(plan.large - plan.small) * shrink, 0.0f}, instrument::body::WIDTH_ID);
}

void InstrumentDrawing::strings()
{
	const float tail = plan.tail() * unit * stretch, spread = plan.spread * unit, narrow = plan.neck > 0.0f ? plan.nut * unit * 0.72f : spread;
	const bool boxed = plan.neck <= 0.0f, tied = plan.boxed && !boxed;
	const int played = plan.strings / 2;
	const auto steel = PLAIN_STEEL.brighter(0.4f);
	if (t.tarab) // under the others, on their own small bridge
		for (int i = 0; i < 6; ++i)
		{
			const float x = spread * (0.9f * (i - 2.5f) / 2.5f);
			s.line(put(segment({x, seat - 0.12f * unit}, {x * 0.8f, nut + 14.0f})), 0.8f, 0.55f);
		}
	for (int i = 0; i < plan.strings; ++i)
	{
		const float share = plan.strings > 1 ? 2.0f * i / (plan.strings - 1.0f) - 1.0f : 0.0f;
		const Spot over(spread * share, seat), end(narrow * share, nut);
		if (!tied)
			s.line(put(segment(over, {boxed ? over.x : 0.12f * over.x, tail - 5.0f})), 0.9f, 0.45f, steel);
		if (i == played)
			continue;
		s.line(put(segment(over, end)), 0.9f, 0.5f, steel);
	}
	// The one that sounds.
	const float share = plan.strings > 1 ? 2.0f * played / (plan.strings - 1.0f) - 1.0f : 0.0f;
	const float half = 0.7f + 1.6f * s.pose.thickness, reach = juce::jmin(9.0f, 0.16f * unit);
	const auto shape = [&](float k) { return [=](float u) { return put(Spot(spread * share + (narrow - spread) * share * u + k * swayAt(u, reach), seat + (nut - seat) * u)); }; };
	if (s.pose.energy > 0.0f)
		for (float k : {-1.0f, -0.5f, 0.5f})
			s.line(Ribbon(shape(k), [](float) { return 1.0f; }).inner(0.0f), 1.0f, 0.45f);
	s.fill(Ribbon(shape(1.0f), [half](float) { return half; }).outline(), 1.0f);
	s.line(Ribbon(shape(1.0f), [](float) { return 1.0f; }).inner(0.0f), 1.0f, 0.7f, juce::Colours::white);
}

void InstrumentDrawing::bridge()
{
	const float half = plan.bridge * unit, thick = 6.0f;
	const auto stand = [&](Spot at, float reach, float depth)
	{
		s.fill(put(box(at.x - reach + 1.5f, at.y - 0.5f * depth + 2.5f, at.x + reach + 1.5f, at.y + 0.5f * depth + 2.5f)), 0.4f, juce::Colours::black);
		Path plate;
		plate.addRoundedRectangle(at.x - reach, at.y - 0.5f * depth, 2.0f * reach, depth, 1.6f);
		s.fill(put(plate), shaded(BONE, {at.x, at.y - depth}, BONE.darker(0.45f), {at.x, at.y + depth}, false));
	};
	if (plan.neck > 0.0f)
	{
		if (t.tarab)
			stand({0.0f, seat - 0.12f * unit}, half * 0.62f, 3.0f);
		stand({0.0f, seat}, half, thick);
	}
	else // one for each string, along a slant
		for (int i = 0; i < plan.strings; ++i)
		{
			const float share = 2.0f * i / (plan.strings - 1.0f) - 1.0f;
			stand({plan.spread * unit * share, seat + 0.55f * unit * share}, 3.0f, 4.0f);
		}
	pull({-half - 6.0f, seat}, {0.0f, -2.0f * 0.72f * plan.length * unit}, instrument::body::SEAT_ID);
	// The end of the strings, which makes them longer.
	const float end = plan.neck > 0.0f ? plan.nut * unit : plan.spread * unit;
	s.line(put(segment({-end, nut}, {end, nut})), 3.0f, 1.0f, BONE);
	pull({-end - (plan.neck > 0.0f ? 8.0f : -4.0f), nut}, {0.0f, -NUT_TRAVEL}, "size");
	if (plan.neck > 0.0f)
		return;
	const float out = end + 3.0f + PEG * s.pose.tension; // a box has pins instead of pegs
	s.line(put(segment({end, nut}, {out, nut})), 2.4f, 0.9f, BONE);
	pull({out, nut}, {PEG, 0.0f}, "tension");
}

void InstrumentDrawing::hands()
{
	const float speaking = nut - seat, touch = seat + speaking * s.pose.strike;
	const float x = swayAt(s.pose.strike, juce::jmin(9.0f, 0.16f * unit));
	s.line(put(segment({24.0f, touch + 10.0f}, {x + 3.0f, touch + 1.0f})), 3.0f, 0.95f, BONE);
	pull({27.0f, touch + 11.0f}, {0.0f, speaking}, "pos"); // a handle holds still for the hand, whatever sounds
	if (t.listen >= 1.0f) // only the body is heard
		return;
	const float at = seat + speaking * s.pose.listen, side = -juce::jmax(24.0f, plan.neck * unit + 18.0f);
	s.ear(put(Spot(side, at)), put(Spot(side + 12.0f, at)), put(Spot(-2.0f, at)));
	pull({side - 11.0f, at}, {0.0f, speaking}, "pickup");
}

// Under the bridge, as if the instrument were sawn: the table and its arch, the bridge on its feet, the air in the bowl.
void InstrumentDrawing::through()
{
	const auto place = juce::AffineTransform::translation(rim);
	const auto lay = [&place](Path path) { path.applyTransform(place); return path; };
	const float half = unit, deep = between(14.0f, deepest, t.depth), rise = skin ? 0.0f : RISE * t.arch, thick = between(1.6f, 10.0f, t.thickness);
	const auto lift = [this](float across) // px, as the table moves there
	{
		if (t.section.empty() || std::abs(across) >= FREE)
			return 0.0f;
		const float at = 0.5f * (across / FREE + 1.0f) * (t.section.size() - 1.0f);
		const auto i = static_cast<std::size_t>(at);
		const float next = t.section[juce::jmin(i + 1, t.section.size() - 1)];
		return LIFT * (t.section[i] + (next - t.section[i]) * (at - i));
	};
	const auto restAt = [rise](float across) { return -rise * (1.0f - across * across); };
	const auto heightAt = [=](float across) { return restAt(across) - lift(across); };

	Path inside;
	inside.startNewSubPath(-half, 0.0f);
	if (plan.boxed)
	{
		const float corner = juce::jmin(9.0f, 0.4f * deep);
		inside.lineTo(-half, deep - corner);
		inside.quadraticTo(-half, deep, -half + corner, deep);
		inside.lineTo(half - corner, deep);
		inside.quadraticTo(half, deep, half, deep - corner);
		inside.lineTo(half, 0.0f);
	}
	else
	{
		inside.cubicTo(-1.15f * half, 0.62f * deep, -0.66f * half, deep, 0.0f, deep);
		inside.cubicTo(0.66f * half, deep, 1.15f * half, 0.62f * deep, half, 0.0f);
	}
	Path air(inside);
	air.quadraticTo(0.0f, -2.0f * rise, -half, 0.0f);
	air.closeSubPath();
	const auto breath = s.pose.colour.withMultipliedAlpha(0.16f + 0.3f * s.pose.energy);
	s.fill(lay(air), juce::ColourGradient(breath, rim.translated(0.0f, -rise), juce::Colour(0xff120B08).withAlpha(0.75f), rim.translated(0.0f, deep), false));
	s.line(lay(inside), 5.0f, 1.0f, bowl);
	s.line(lay(inside), 1.4f, 0.35f, bowl.brighter(0.9f));

	const Ribbon table([=](float u) { const float across = 2.0f * u - 1.0f; return rim + Spot(across * half, heightAt(across)); }, [thick](float) { return 0.5f * thick; });
	s.fill(table.outline(), juce::ColourGradient(wood.brighter(0.35f), rim.translated(0.0f, -rise - thick), wood.darker(0.3f), rim.translated(0.0f, thick), false));
	s.line(table.inner(1.0f), 1.6f, 1.0f);
	const float fold = 4.0f + FOLD * t.tension; // the further it is pulled down over the rim, the tighter the skin
	if (skin)
		for (float side : {-1.0f, 1.0f})
		{
			s.line(lay(segment({side * (half + 1.5f), 0.0f}, {side * (half + 2.5f), fold})), 3.0f, 0.95f, wood);
			s.line(lay(segment({side * (half - 2.0f), fold}, {side * (half + 5.0f), fold})), 1.6f, 0.9f, BONE.darker(0.3f)); // the lace that holds it
		}

	// The bridge, and the strings over it.
	const auto &shape = instrument::body::SHAPES[t.kind];
	const bool single = plan.neck <= 0.0f;
	const float reach = single ? 7.0f : plan.bridge * half, tall = between(3.0f, 17.0f, t.bridge);
	const float feet = shape.bridge.hollow ? FOOT : 0.0f, stands = heightAt(0.6f * plan.bridge) - 0.5f * thick, under = stands - feet, top = under - tall;
	if (single)
		s.fill(lay(poly({{-reach, stands}, {-2.0f, top - 6.0f}, {2.0f, top - 6.0f}, {reach, stands}}, true)), 1.0f, BONE.darker(0.15f));
	else
	{
		Path plate;
		plate.addRoundedRectangle(-reach, top, 2.0f * reach, tall, juce::jmin(2.5f, 0.5f * tall));
		if (feet > 0.0f)
			for (float side : {-1.0f, 1.0f})
				s.fill(lay(box(side * reach * 0.89f - 3.0f, under - 1.0f, side * reach * 0.89f + 3.0f, heightAt(side * plan.bridge * 0.89f) - 0.4f * thick)), 1.0f, BONE.darker(0.35f));
		s.fill(lay(plate), juce::ColourGradient(BONE, rim.translated(0.0f, top), BONE.darker(0.4f), rim.translated(0.0f, under), false));
	}
	const float over = single ? top - 6.0f : top, across = single ? 0.0f : 0.72f * reach, radius = 2.0f + 3.6f * s.pose.thickness;
	const int count = single ? 1 : plan.strings, played = count / 2;
	for (int i = 0; i < count; ++i)
	{
		const float x = count > 1 ? across * (2.0f * i / (count - 1.0f) - 1.0f) : 0.0f;
		if (i != played)
			s.fill(lay(oval(x, over - 2.2f, 1.5f, 1.5f)), 0.8f, PLAIN_STEEL.brighter(0.3f));
	}
	const float x = count > 1 ? across * (2.0f * played / (count - 1.0f) - 1.0f) : 0.0f;
	const Spot wire(x, over - radius - 0.4f - std::abs(swayAt(0.5f, 5.0f)));
	s.fill(lay(oval(wire.x, wire.y, radius, radius)), 1.0f);
	s.line(lay(oval(wire.x, wire.y, radius, radius)), 1.4f, 1.0f);

	const auto grip = [&](Spot at, Spot way, const char *knob) { s.pull(rim + at, way, knob); };
	const float carried = lift(0.6f * plan.bridge); // px, by the table under it: the handles stay where it rests
	const Spot gauge(x + radius + 9.0f + 26.0f * s.pose.thickness, over + carried - radius - 0.4f);
	s.line(lay(segment({wire.x + radius, wire.y}, gauge)), 1.0f, 0.4f, BONE);
	grip(gauge, {26.0f, 0.0f}, "thickness");
	if (skin)
		grip({-half - 4.0f, fold}, {0.0f, FOLD}, instrument::body::TENSION_ID);
	else
		grip({-0.55f * half, restAt(-0.55f) - 0.5f * thick - 6.0f}, {0.0f, -LEVER}, instrument::body::ARCH_ID);
	grip({0.62f * half, restAt(0.62f) + 0.5f * thick + 7.0f}, {0.0f, LEVER}, instrument::body::THICKNESS_ID);
	grip({-reach - 7.0f, top + carried + (single ? 4.0f : 0.0f)}, {0.0f, -LEVER}, instrument::body::BRIDGE_ID);
	grip({0.0f, deep}, {0.0f, deepest - 14.0f}, instrument::body::DEPTH_ID);
}
