// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/bodies/InstrumentDrawing.h"
#include <algorithm>
#include <cmath>
#include "core/bodies/BodyConstants.hpp"
#include "core/strings/StringLayoutConstants.hpp"
#include "models/window/ui.hpp"
#include "style/Textures.h"
#include "style/bodies/BodyDrawings.h"
#include "style/bodies/TableVeins.h"

using namespace sketch;

namespace
{
	const juce::Colour GOURD(0xff9A6536), CASE(0xff5C3524), BRASS(0xffC9A444), PLAIN_STEEL(0xff9AA5AB), DARK_WOOD(0xff4A2A1C);
	constexpr float FREE = InstrumentPlan::FREE;
	constexpr float NUT_TRAVEL = 40.0f;			 // px the end of the strings moves over the knob
	constexpr float PEG = 22.0f;				 // px it comes out by over the knob
	constexpr float LEVER = 60.0f;				 // px of the pulls that would be too short to be fine
	constexpr float FOLD = 22.0f;				 // px of skin pulled down over the rim, at the end of the knob
	constexpr float FOOT = 5.0f;				 // px, height of the feet of a bridge
	constexpr float RISE = 24.0f, LIFT = 6.0f;	 // px, of the highest arch, and of the table when it moves
	constexpr float SWING = 9.0f, HOP = 5.0f;	 // px, of the strongest stroke on a whole string: from above, and over the bridge
	constexpr float CUT = 1.6f;					 // a string cut through is seen this much larger than from above
	constexpr float APART = 1.8f;				 // px between two strings that can be told apart
	constexpr std::size_t CROWD = 24;			 // strings, from which they may not be
	constexpr float MARGIN = 6.0f;				 // px between a bridge that slides and the ends of its box
	constexpr float PLECTRUM = 24.0f, EAR = 24.0f; // px from the middle, of the hand and of the ear
	constexpr float PLAYED = 0.95f, RHYTHM = 0.75f, ANSWERS = 0.5f; // how much each kind of string stands out at rest

	// What a wood looks like: its colour, its veins across the table and how far they stray. A spruce or a cedar is cut to show
	// them tight and straight.
	struct Grain
	{
		juce::Colour colour;
		int veins;
		float wander;
	};

	Grain grainOf(int wood)
	{
		using namespace instrument;
		switch (wood)
		{
		case TableWoods::Teak: return {juce::Colour(0xffA06B3A), 27, 0.014f};
		case TableWoods::Spruce: return {juce::Colour(0xffD6AE70), 44, 0.003f};
		case TableWoods::RedCedar: return {juce::Colour(0xffA85F3A), 40, 0.004f};
		case TableWoods::Paulownia: return {juce::Colour(0xffCFB184), 22, 0.018f};
		case TableWoods::Goatskin: return {juce::Colour(0xffD9C6A2), 0, 0.0f};
		case TableWoods::Snakeskin: return {juce::Colour(0xffA8925C), 0, 0.0f};
		default: return {juce::Colour(0xff8E4F30), 30, 0.012f}; // tun
		}
	}

	// Another bridge than the one of the body, as wide as it is on the usual size of that body.
	constexpr float STRUNG = 0.9f; // of its width, between its outer strings
	bool own(const ui::TablePose &t) { return t.carrier == instrument::BridgeAsBuilt; }
	float widthOf(const ui::TablePose &t)
	{
		return juce::jmin(0.9f, static_cast<float>(instrument::body::bridgeOf(t.kind, t.carrier).width / instrument::body::SHAPES[t.kind].width));
	}

	float between(float low, float high, float share) { return low + (high - low) * juce::jlimit(0.0f, 1.0f, share); }
}

void bodies::drawInstrument(BodySketch &s) { InstrumentDrawing drawn(s); }

InstrumentDrawing::InstrumentDrawing(BodySketch &sheet)
	: s(sheet), t(sheet.pose.table), plan(InstrumentPlan::of(t.kind)), wood(grainOf(t.wood).colour), bowl(plan.boxed ? CASE : GOURD),
	  skin(instrument::TableWoods::get(t.wood).skin()), spread(own(t) ? plan.spread : STRUNG * widthOf(t)), bearing(own(t) ? plan.bridge : widthOf(t)),
	  carved(t.carrier == instrument::BridgeViolin || t.carrier == instrument::BridgePiano ? MAPLE : BONE)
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
	if (boxed()) // as long as its strings
	{
		stretch = between(0.72f, 1.0f, size);
		end = -plan.shoulder.y * unit * stretch - 9.0f;
	}
	turned = (cut ? juce::AffineTransform() : juce::AffineTransform::rotation(juce::MathConstants<float>::halfPi)).translated(middle);
	nut = -end;
	const float low = 0.72f * plan.length * unit, usual = -static_cast<float>(instrument::body::SHAPES[t.kind].seat / (0.5 * instrument::body::SHAPES[t.kind].width)) * unit;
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

float InstrumentDrawing::neckAt(float along) const
{
	const float wide = plan.neck * unit, thin = plan.nut * unit;
	return wide + (thin - wide) * juce::jlimit(0.0f, 1.0f, (along - foot()) / (nut - foot()));
}

InstrumentDrawing::Spot InstrumentDrawing::bridgeUnder(const ui::StringPose &string) const
{
	const float x = string.laid.over * spread * unit;
	if (!boxed() || string.laid.stands <= 0.0f)
		return {x, seat};
	const float tail = plan.tail() * unit * stretch;
	return {x, juce::jlimit(nut + MARGIN, tail - MARGIN, nut + (tail - nut) * string.laid.stands + seat)};
}

Strand InstrumentDrawing::strand(const ui::StringPose &string, float ahead) const
{
	const auto bridge = bridgeUnder(string) + Spot(0.0f, ahead);
	const float ends = boxed() && string.laid.stands > 0.0f ? nut : bridgeUnder(string).y + (nut - bridgeUnder(string).y) * string.reach;
	return {s, string, bridge, {string.laid.end * (boxed() ? spread * unit : neckAt(ends)), ends}, juce::jmin(SWING, 0.16f * unit), gapIn(s.pose.strings.played) < APART ? 0.3f * APART : unit};
}

bool InstrumentDrawing::drawn(const std::vector<ui::StringPose> &strings, std::size_t index) const
{
	const float gap = gapIn(strings);
	return strings[index].there() && (strings[index].energy > 0.0f || gap >= APART || index % static_cast<std::size_t>(std::ceil(APART / gap)) == 0);
}

float InstrumentDrawing::gapIn(const std::vector<ui::StringPose> &strings) const
{
	const float wide = strings.size() < CROWD ? 0.0f : std::abs(bridgeUnder(strings.back()).x - bridgeUnder(strings.front()).x);
	return wide > 0.0f ? wide / static_cast<float>(strings.size() - 1) : APART;
}

const ui::StringPose *InstrumentDrawing::nearest(float from, bool leftwards) const
{
	const ui::StringPose *found = nullptr;
	for (const auto &string : s.pose.strings.played)
	{
		const float x = bridgeUnder(string).x;
		if ((leftwards ? x < from : x > from) && (found == nullptr || (x > bridgeUnder(*found).x) == leftwards))
			found = &string;
	}
	return found;
}

const ui::StringPose *InstrumentDrawing::loudest() const
{
	const auto &played = s.pose.strings.played;
	const auto most = std::max_element(played.begin(), played.end(), [](const auto &a, const auto &b) { return a.energy < b.energy; });
	return most != played.end() && most->energy > 0.0f ? &*most : nearest(PLECTRUM, true);
}

void InstrumentDrawing::above()
{
	auto shade = plan.outline(unit);
	shade.applyTransform(juce::AffineTransform::scale(1.0f, stretch).translated(3.0f, 5.0f));
	s.fill(put(shade), 0.35f, juce::Colours::black);
	if (!boxed())
		neck();
	table();
	sympathetic();
	bridge();
	strings();
	hands();
	lines();
}

void InstrumentDrawing::neck()
{
	const float foot = this->foot(), wide = plan.neck * unit, thin = plan.nut * unit, head = nut - 15.0f;
	const auto colour = skin ? PLAIN_STEEL : DARK_WOOD;
	s.fill(put(poly({{-wide, foot}, {-thin, nut}, {-thin * 0.8f, head}, {thin * 0.8f, head}, {thin, nut}, {wide, foot}}, true)),
		   shaded(colour.brighter(0.35f), {-0.3f * wide, 0.0f}, colour.darker(0.45f), {wide * 1.1f, 0.0f}, false));
	for (float side : {-1.0f, 1.0f})
		s.line(put(segment({side * wide, foot}, {side * thin, nut})), 1.2f, 0.55f, BONE);
	for (int n = 1; n <= plan.frets; ++n)
	{
		const float y = seat + (nut - seat) * std::exp2(-static_cast<float>(n) / 12.0f);
		if (y > foot - 10.0f)
			break;
		const float half = neckAt(y) * (plan.arched ? 1.12f : 1.0f);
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
	const TableVeins veins(plan, unit, stretch, t.relief);
	const auto grain = grainOf(t.wood);
	s.fill(put(t.wood == instrument::TableWoods::Snakeskin ? veins.scales() : skin ? veins.skin() : veins.wood(grain.veins, grain.wander)), 0.5f, wood.darker(0.9f));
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
	const float aside = boxed() ? 4.0f : spread * unit + 7.0f; // of the strings
	pull({-open * t.hole * 0.7f - aside, plan.opening * unit * stretch - open * t.hole * 0.7f}, {-juce::jmax(LEVER, open), 0.0f}, instrument::body::HOLE_ID);
	const float shrink = unit / between(plan.small, plan.large, t.width);
	pull({unit, 0.14f * unit}, {(plan.large - plan.small) * shrink, 0.0f}, instrument::body::WIDTH_ID);
}

void InstrumentDrawing::stand(Spot at, float reach, float depth)
{
	s.fill(put(box(at.x - reach + 1.5f, at.y - 0.5f * depth + 2.5f, at.x + reach + 1.5f, at.y + 0.5f * depth + 2.5f)), 0.4f, juce::Colours::black);
	Path plate;
	plate.addRoundedRectangle(at.x - reach, at.y - 0.5f * depth, 2.0f * reach, depth, 1.6f);
	s.fill(put(plate), shaded(carved, {at.x, at.y - depth}, carved.darker(0.45f), {at.x, at.y + depth}, false));
}

void InstrumentDrawing::pin(Spot at, float radius) { s.fill(put(oval(at.x, at.y, radius, radius)), 0.95f, BONE); }

// They run over a small bridge of their own, then under the frets and through the neck, each by its hole.
void InstrumentDrawing::sympathetic()
{
	const auto &strings = s.pose.strings.sympathetic;
	if (strings.empty())
		return;
	const float ahead = -0.12f * unit, half = spread * unit;
	const auto &ends = instrument::layout::SYMPATHETIC_OVER;
	stand({0.5f * (ends[0] + ends[1]) * half, seat + ahead}, 0.5f * (ends[0] - ends[1]) * half + 1.5f, 3.0f);
	for (const auto &string : strings)
		if (string.there())
		{
			const auto drawn = strand(string, ahead);
			drawn.draw(s, turned, ANSWERS, false);
			pin(drawn.still(1.0f), 1.0f);
		}
}

void InstrumentDrawing::strings()
{
	const float tail = plan.tail() * unit * stretch - 5.0f;
	const bool tied = plan.boxed && !boxed(); // to the bridge itself
	const std::pair<const std::vector<ui::StringPose> &, float> layers[] = {{s.pose.strings.drones, RHYTHM}, {s.pose.strings.played, PLAYED}};
	Path below;
	for (const auto &[strings, presence] : layers)
		for (std::size_t i = 0; i < strings.size(); ++i)
			if (drawn(strings, i))
				below.addPath(strand(strings[i]).shape());
	below.applyTransform(turned.translated(1.1f, 1.3f));
	s.fill(below, 0.33f, juce::Colours::black); // their shadow
	for (const auto &[strings, presence] : layers)
		for (std::size_t i = 0; i < strings.size(); ++i)
		{
			if (!drawn(strings, i))
				continue;
			const auto wire = strand(strings[i]);
			const auto over = wire.still(0.0f);
			if (!tied)
				s.line(put(segment(over, {boxed() ? over.x : 0.12f * over.x, tail})), 0.9f, 0.45f, wire.metal());
			wire.draw(s, turned, presence, true);
			if (strings[i].reach < 1.0f)
				pin(wire.still(1.0f), 1.6f);
		}
}

void InstrumentDrawing::bridge()
{
	const float half = bearing * unit;
	const float thick = own(t) ? 6.0f : juce::jlimit(2.5f, 7.0f, 6.0f * static_cast<float>(instrument::body::bridgeOf(t.kind, t.carrier).foot / instrument::body::BRIDGES[instrument::BridgeSitar].foot));
	if (boxed())
		for (const auto &string : s.pose.strings.played)
			stand(bridgeUnder(string), 3.0f, 4.0f);
	else
		stand({0.0f, seat}, half, thick);
	pull({-half - 6.0f, seat}, {0.0f, -2.0f * 0.72f * plan.length * unit}, instrument::body::SEAT_ID);
	// The end of the strings, which makes them longer.
	const float end = boxed() ? spread * unit : plan.nut * unit;
	s.line(put(segment({-end, nut}, {end, nut})), 3.0f, 1.0f, BONE);
	pull({-end - (boxed() ? -4.0f : 8.0f), nut}, {0.0f, -NUT_TRAVEL}, "size");
	if (!boxed())
		return;
	const float out = end + 3.0f + PEG * s.pose.tension; // a box has pins instead of pegs
	s.line(put(segment({end, nut}, {out, nut})), 2.4f, 0.9f, BONE);
	pull({out, nut}, {PEG, 0.0f}, "tension");
}

void InstrumentDrawing::hands()
{
	if (const auto *string = nearest(PLECTRUM - 4.0f, true))
	{
		const auto plucked = strand(*string);
		const float from = plucked.still(0.0f).y, speaking = nut - from, touch = from + speaking * s.pose.strike;
		const auto tip = plucked.at(s.pose.strike);
		s.line(put(segment({PLECTRUM, touch + 10.0f}, {tip.x + 3.0f, tip.y + 1.0f})), 3.0f, 0.95f, BONE);
		pull({PLECTRUM + 3.0f, touch + 11.0f}, {0.0f, speaking}, "pos"); // a handle holds still for the hand, whatever sounds
	}
	if (t.listen >= 1.0f) // only the body is heard
		return;
	const float side = -juce::jmax(EAR, plan.neck * unit + 18.0f);
	if (const auto *string = nearest(side + 14.0f, false))
	{
		const auto heard = strand(*string).still(s.pose.listen);
		s.ear(put(Spot(side, heard.y)), put(Spot(side + 12.0f, heard.y)), put(Spot(heard.x - 2.0f, heard.y)));
		pull({side - 11.0f, heard.y}, {0.0f, nut - strand(*string).still(0.0f).y}, "pickup");
	}
}

void InstrumentDrawing::lines()
{
	using On = ui::TouchLine::On;
	const auto lay = [this](const std::vector<ui::StringPose> &strings, On on)
	{
		for (std::size_t i = 0; i < strings.size(); ++i)
			if (strings[i].there())
			{
				const auto drawn = strand(strings[i]);
				s.play({put(drawn.still(0.0f)), put(drawn.still(1.0f)), on, static_cast<int>(i)});
			}
	};
	const auto &strings = s.pose.strings;
	lay(strings.played, strings.played.size() > 1 ? On::String : On::Body); // one alone stands for those of every key
	lay(strings.drones, On::Drone);
}

// Under the bridge, as if the instrument were sawn: the table and its arch, the bridge on its feet, the air in the bowl.
void InstrumentDrawing::through()
{
	const auto place = juce::AffineTransform::translation(rim);
	const auto lay = [&place](Path path) { path.applyTransform(place); return path; };
	const float half = unit, deep = between(14.0f, deepest, t.depth), rise = skin ? 0.0f : RISE * t.arch, thick = between(1.6f, 10.0f, t.thickness);
	const float along = seat / (FREE * unit * plan.length * stretch); // the free table, where the bridge is
	const auto lift = [this, along](float across) { return LIFT * t.relief.at(across / FREE, along); }; // px, as the table moves there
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
	const auto &shape = instrument::body::bridgeOf(t.kind, t.carrier);
	const bool single = boxed();
	const float reach = single ? 7.0f : bearing * half, tall = between(3.0f, 17.0f, t.bridge);
	const float feet = shape.hollow ? FOOT : 0.0f, stands = heightAt(0.6f * bearing) - 0.5f * thick, under = stands - feet, top = under - tall;
	if (single)
		s.fill(lay(poly({{-reach, stands}, {-2.0f, top - 6.0f}, {2.0f, top - 6.0f}, {reach, stands}}, true)), 1.0f, carved.darker(0.15f));
	else
	{
		Path plate;
		plate.addRoundedRectangle(-reach, top, 2.0f * reach, tall, juce::jmin(2.5f, 0.5f * tall));
		if (feet > 0.0f)
			for (float side : {-1.0f, 1.0f})
				s.fill(lay(box(side * reach * 0.89f - 3.0f, under - 1.0f, side * reach * 0.89f + 3.0f, heightAt(side * bearing * 0.89f) - 0.4f * thick)), 1.0f, carved.darker(0.35f));
		s.fill(lay(plate), juce::ColourGradient(carved, rim.translated(0.0f, top), carved.darker(0.4f), rim.translated(0.0f, under), false));
	}
	const float over = single ? top - 6.0f : top;
	const auto cross = [&](const ui::StringPose &string) // where its right side is
	{
		const auto drawn = strand(string);
		const float radius = CUT * drawn.half(), middle = 0.5f * string.speaking;
		const float hop = juce::jmin(HOP, drawn.at(middle).getDistanceFrom(drawn.still(middle)));
		const Spot wire(single ? 0.0f : string.laid.over * spread * half, over - radius - 0.4f - hop);
		s.fill(lay(oval(wire.x, wire.y, radius, radius)), 1.0f, drawn.metal());
		if (string.energy > 0.0f)
			s.line(lay(oval(wire.x, wire.y, radius, radius)), 1.2f, juce::jmin(1.0f, 2.0f * string.energy));
		return wire + Spot(radius, 0.0f);
	};
	Spot side(0.0f, over);
	if (single)
	{
		if (const auto *string = loudest())
			side = cross(*string);
	}
	else
		for (const auto *strings : {&s.pose.strings.drones, &s.pose.strings.played})
			for (std::size_t i = 0; i < strings->size(); ++i)
				if (drawn(*strings, i))
					if (const auto edge = cross((*strings)[i]); edge.x > side.x)
						side = edge;

	const auto grip = [&](Spot at, Spot way, const char *knob) { s.pull(rim + at, way, knob); };
	const float carried = lift(0.6f * bearing); // px, by the table under it: the handles stay where it rests
	const Spot gauge(14.0f + 26.0f * s.pose.thickness, over + carried - 2.0f);
	s.line(lay(segment(side, gauge)), 1.0f, 0.4f, BONE);
	grip(gauge, {26.0f, 0.0f}, "thickness");
	if (skin)
		grip({-half - 4.0f, fold}, {0.0f, FOLD}, instrument::body::TENSION_ID);
	else
		grip({-0.55f * half, restAt(-0.55f) - 0.5f * thick - 6.0f}, {0.0f, -LEVER}, instrument::body::ARCH_ID);
	grip({0.62f * half, restAt(0.62f) + 0.5f * thick + 7.0f}, {0.0f, LEVER}, instrument::body::THICKNESS_ID);
	grip({-reach - 7.0f, top + carried + (single ? 4.0f : 0.0f)}, {0.0f, -LEVER}, instrument::body::BRIDGE_ID);
	grip({0.0f, deep}, {0.0f, deepest - 14.0f}, instrument::body::DEPTH_ID);
}
