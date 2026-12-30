// SPDX-License-Identifier: AGPL-3.0-or-later
// Copyright (C) 2026 Anthony Charretier
#include "style/MandalaInlay.h"
#include <cmath>

namespace
{
	using Figure = instrument::light::PetalFigure;
	using Curve = instrument::light::PetalCurve;
	using Logos = instrument::light::LogosLine;
	constexpr float HEART = 0.38f;						   // of the furthest it moves
	constexpr float PALE = 0.10f;						   // of light in the pieces of the wood
	constexpr float WRITTEN = 0.5f, NEARER = 1.10f, FURTHER = 0.90f, STEP = 0.03f; // the effort that is written; the wood under it and over it, and how softly it turns
	constexpr float SEED = 0.05f, SEED_EDGE = 0.03f;	   // of the disc: the plain wood where the roots meet
	constexpr float SIDE = 0.945f, OPEN = 0.95f;		   // of the half width of a petal: its edge, where its outline starts
	constexpr float FOOT = -0.085f, SHUT = 0.004f, ARCHED = 2.2f, THIN = 0.14f, LEAST = 0.08f; // of its height: how it closes towards the middle, on its axis and at its side, where it is hardly there any more
	constexpr float ROUND = 5.0f;						   // px: nothing that grows has a corner
	constexpr float RIPPLE = 0.035f, DIP = 0.02f, RIPPLES = 1.5f; // of what fills it: its surface is not ruled
	constexpr float LINE = 0.7f, SURFACE = 1.3f, OUTLINE = 1.5f, SLEEPING = 0.8f; // px, half of a line
	constexpr float TALLEST = 1.1f;						   // of the levels that are looked up
	constexpr float THREAD = 0.85f, BROAD = 6.0f;		   // px, half of the line round it: gold, and under the firmest stroke
	constexpr float NIB = 0.4f;							   // how much thinner it is along the nib
	constexpr float NEAR = 24.0f;						   // px: further from the outline, its slope is of no use

	constexpr float TIP = 0.97f, SHOULDERS = 2.4f, MEETING = 0.06f; // how high a petal may go, how full it may be, and how softly it comes under

	float share(float x) { return juce::jlimit(0.0f, 1.0f, x); }

	// Whatever is asked of a petal, it closes: a round tip, inside its circle.
	float closed(float height, float place)
	{
		const float most = TIP * std::pow(1.0f - std::pow(1.0f - share(place), SHOULDERS), 1.0f / SHOULDERS), near = share(0.5f + 0.5f * (most - height) / MEETING);
		return juce::jmax(0.0f, most + near * (height - most) - MEETING * near * (1.0f - near) * share(4.0f * height));
	}
}

// A place of the field and how fast it changes there.
struct MandalaInlay::Moving
{
	float moves, sharp;
	Moving(const Figure::Field &field, const Cell &cell, float span)
	{
		const auto *low = field.data() + cell.at, *high = low + Figure::SIDES;
		const float across = low[1] - low[0], over = high[1] - high[0], a = low[0] + cell.along * across, b = high[0] + cell.along * over;
		moves = a + cell.up * (b - a);
		const float up = (b - a) * (Figure::HEIGHTS - 1) / ((Figure::HIGHEST - Figure::LOWEST) * span), along = (across + cell.up * (over - across)) * (Figure::SIDES - 1) * cell.narrow;
		sharp = 1.0f / std::sqrt(up * up + along * along + 1.0e-8f);
	}
};

MandalaInlay::Cell MandalaInlay::cellOf(const Dot &dot)
{
	const float h = juce::jlimit(0.0f, Figure::HEIGHTS - 1.001f, Figure::rowOf(dot.height)), s = dot.side * (Figure::SIDES - 1);
	const int row = static_cast<int>(h), column = juce::jmin(Figure::SIDES - 2, static_cast<int>(s));
	return {row * Figure::SIDES + column, h - static_cast<float>(row), s - static_cast<float>(column), 1.0f / dot.arc};
}

MandalaInlay::Ink MandalaInlay::ink(juce::Colour colour)
{
	return {static_cast<float>(colour.getRed()), static_cast<float>(colour.getGreen()), static_cast<float>(colour.getBlue())};
}

void MandalaInlay::put(juce::uint8 *pixels, int at, const Ink &c, float alpha)
{
	const auto byte = [alpha](float v) { return static_cast<juce::uint8>(juce::jlimit(0.0f, 255.0f, v * alpha + 0.5f)); };
	reinterpret_cast<juce::PixelARGB *>(pixels)[at].setARGB(byte(255.0f), byte(c.r), byte(c.g), byte(c.b));
}

juce::Point<float> MandalaInlay::placeOf(int petal, float place, float height, int side)
{
	const float angle = axis(petal) + static_cast<float>(side) * (1.0f - place) * OPEN * 0.5f * TURN / PETALS;
	return juce::Point<float>().getPointOnCircumference(DISC * (ROOT + (1.0f - ROOT) * closed(height, place)), angle);
}

int MandalaInlay::petalAt(juce::Point<float> from)
{
	const float reach = from.getDistanceFromOrigin() / DISC, angle = std::atan2(from.x, -from.y) / TURN;
	return reach < SEED || reach > 1.0f ? -1 : static_cast<int>((angle - std::floor(angle)) * PETALS) % PETALS;
}

bool MandalaInlay::make(int side, float scale, const Inlay::Matter &matter)
{
	if (side == width && matter == made && scale == fine)
		return false;
	made = matter;
	fine = scale;
	width = side;
	picture = {};
	for (auto &petal : petals)
		petal.clear();
	for (auto &one : cuts)
		one = {};
	rims.clear();
	if (side <= 0)
		return true;
	picture = juce::Image(juce::Image::ARGB, side, side, true, juce::SoftwareImageType());
	const float half = 0.5f * static_cast<float>(side), disc = DISC * half;
	span = (1.0f - ROOT) * disc;
	const juce::Image::BitmapData pixels(picture, juce::Image::BitmapData::readOnly);
	const int stride = pixels.lineStride / pixels.pixelStride;
	const Figure figure; // the same all round, each petal the mirror of the next: the wood has no seam
	for (int y = 0; y < side; ++y)
		for (int x = 0; x < side; ++x)
		{
			const float across = static_cast<float>(x) + 0.5f - half, down = static_cast<float>(y) + 0.5f - half, reach = std::hypot(across, down);
			if (reach >= half)
				continue;
			const float angle = std::atan2(across, -down), whole = angle < 0.0f ? angle + TURN : angle;
			const int petal = juce::jmin(PETALS - 1, static_cast<int>(whole / TURN * PETALS));
			const float open = 0.5f * TURN / PETALS;
			Dot dot{y * stride + x, (reach / disc - ROOT) / (1.0f - ROOT), juce::jmin(1.0f, std::abs(whole - axis(petal)) / open), juce::jmax(1.0f, reach * open), {}};
			dot.wood = woodAt(dot, figure.resting());
			if (reach < disc - BROAD * fine)
			{
				petals[static_cast<std::size_t>(petal)].push_back(dot);
				continue;
			}
			const float slice = whole / TURN * Logos::SLICES;
			const int stop = juce::jmin(Logos::SLICES - 1, static_cast<int>(slice));
			rims.push_back({dot.at, stop, slice - static_cast<float>(stop), reach, dot.wood, Shown::Nothing});
		}
	return true;
}

MandalaInlay::Ink MandalaInlay::woodAt(const Dot &dot, const Figure::Field &field) const
{
	const auto wood = ink(made.wood), pale = ink(made.pale);
	const Moving here(field, cellOf(dot), span);
	auto dark = mix(wood, pale, PALE * (share(0.5f + here.moves * here.sharp) + share(0.5f + (here.moves - HEART) * here.sharp)));
	const float past = share(0.5f + (dot.height - Curve::heightOf(WRITTEN)) / STEP), tone = NEARER + (FURTHER - NEARER) * past * past * (3.0f - 2.0f * past);
	dark = {dark.r * tone, dark.g * tone, dark.b * tone};
	return mix(dark, wood, share((SEED + SEED_EDGE - (ROOT + (1.0f - ROOT) * dot.height)) / SEED_EDGE));
}

void MandalaInlay::border(const Logos &line)
{
	if (picture.isNull())
		return;
	struct Stop
	{
		float reach, half, tilt;
		Ink colour;
	};
	std::array<Stop, Logos::SLICES + 1> stops;
	const auto &points = line.points();
	const float size = 0.5f * static_cast<float>(width);
	const auto gold = mix({0.0f, 0.0f, 0.0f}, ink(made.thread), 0.9f);
	for (int i = 0; i < Logos::SLICES; ++i)
	{
		const auto at = static_cast<std::size_t>(i);
		const auto &point = points[at];
		const float next = points[static_cast<std::size_t>((i + 1) % Logos::SLICES)].reach, last = points[static_cast<std::size_t>((i + Logos::SLICES - 1) % Logos::SLICES)].reach;
		const float slope = (next - last) * 0.5f * Logos::SLICES / (TURN * point.reach);
		// A broad nib, held at 45 degrees.
		const float heading = TURN * static_cast<float>(i) / Logos::SLICES - std::atan(slope), nib = 1.0f - NIB + NIB * std::abs(std::sin(heading - 0.125f * TURN));
		stops[at] = {point.reach * size, fine * (THREAD + (BROAD - THREAD) * nib * point.half), 1.0f / std::sqrt(1.0f + slope * slope), mix(gold, {255.0f * point.red, 255.0f * point.green, 255.0f * point.blue}, point.ink)};
	}
	stops[Logos::SLICES] = stops[0];
	juce::Image::BitmapData pixels(picture, juce::Image::BitmapData::readWrite);
	for (auto &one : rims)
	{
		const auto &from = stops[static_cast<std::size_t>(one.stop)], &to = stops[static_cast<std::size_t>(one.stop) + 1];
		const float inside = (from.reach + one.part * (to.reach - from.reach) - one.reach) * from.tilt, half = from.half + one.part * (to.half - from.half);
		const float drawn = share(0.5f + half - std::abs(inside));
		const auto shows = drawn > 0.0f ? Shown::Line : inside > 0.0f ? Shown::Wood : Shown::Nothing;
		if (shows != Shown::Line && shows == one.shown)
			continue;
		one.shown = shows;
		if (shows == Shown::Line)
			put(pixels.data, one.at, mix(one.wood, mix(from.colour, to.colour, one.part), drawn), juce::jmax(drawn, share(0.5f + inside)));
		else
			put(pixels.data, one.at, one.wood, shows == Shown::Wood ? 1.0f : 0.0f);
	}
}

void MandalaInlay::cut(int index, const std::vector<float> &outline)
{
	auto &made = cuts[static_cast<std::size_t>(index)];
	made.outline = outline;
	made.dots.clear();
	// Everything that only depends on a side is worked out first.
	std::array<float, SLICES + 1> lean, surface, foot, steep;
	float wide = OPEN; // of the half width: a slender petal has a slender foot
	for (int i = 1; i <= SLICES; ++i)
		if (const float before = outline[static_cast<std::size_t>(i) - 1], here = outline[static_cast<std::size_t>(i)]; before >= THIN && here < THIN)
			wide = juce::jmin(OPEN, (static_cast<float>(i - 1) + (before - THIN) / (before - here)) / SLICES);
	wide = juce::jmax(LEAST, wide);
	for (int i = 0; i <= SLICES; ++i)
	{
		const float side = static_cast<float>(i) / SLICES;
		surface[static_cast<std::size_t>(i)] = 1.0f / (1.0f + RIPPLE * std::cos(TURN * RIPPLES * side) - DIP);
		foot[static_cast<std::size_t>(i)] = FOOT + (SHUT - FOOT) * std::pow(side / wide, ARCHED);
		steep[static_cast<std::size_t>(i)] = (SHUT - FOOT) * ARCHED / wide * std::pow(side / wide, ARCHED - 1.0f) * span;
		lean[static_cast<std::size_t>(i)] = (outline[static_cast<std::size_t>(juce::jmin(SLICES, i + 1))] - outline[static_cast<std::size_t>(juce::jmax(0, i - 1))]) * 0.5f * SLICES * span;
	}
	const float soft = ROUND * fine;
	juce::Image::BitmapData pixels(picture, juce::Image::BitmapData::readWrite);
	for (const auto &dot : petals[static_cast<std::size_t>(index)])
	{
		const float slice = dot.side * SLICES;
		const int at = juce::jmin(SLICES - 1, static_cast<int>(slice));
		const auto i = static_cast<std::size_t>(at);
		float inside = (outline[i] + (slice - static_cast<float>(at)) * (outline[i + 1] - outline[i]) - dot.height) * span;
		if (std::abs(inside) < NEAR * fine)
		{
			const float tilt = lean[i] / dot.arc;
			inside /= std::sqrt(1.0f + tilt * tilt);
		}
		const float part = slice - static_cast<float>(at), rise = steep[i] / dot.arc;
		// Under its lowest place, it is at least that far.
		const float under = juce::jmin((dot.height - foot[i] - part * (foot[i + 1] - foot[i])) * span / std::sqrt(1.0f + rise * rise), (dot.height - FOOT) * span);
		for (const float other : {under, (SIDE - dot.side) * dot.arc})
		{
			const float near = share(0.5f + 0.5f * (other - inside) / soft); // the nearer of the two, round where they meet
			inside = other + near * (inside - other) - soft * near * (1.0f - near);
		}
		if (inside <= -OUTLINE * fine - 0.5f)
		{
			put(pixels.data, dot.at, dot.wood);
			continue;
		}
		const float height = dot.height * surface[i];
		made.dots.push_back({dot.at, juce::jlimit(0, LEVELS - 1, static_cast<int>(height / TALLEST * LEVELS + 0.5f)), cellOf(dot), inside, height, dot.wood});
	}
}

void MandalaInlay::paint(int index, const PetalLook &look)
{
	if (picture.isNull() || look.figure == nullptr)
		return;
	std::vector<float> outline(SLICES + 1);
	for (int i = 0; i <= SLICES; ++i)
	{
		const float place = 1.0f - static_cast<float>(i) / (SLICES * OPEN);
		outline[static_cast<std::size_t>(i)] = closed(look.outline.at(place), place);
	}
	if (outline != cuts[static_cast<std::size_t>(index)].outline)
		cut(index, outline);
	std::array<float, LEVELS> ringed{}, front{}; // what only depends on a height
	const auto trace = [&](std::array<float, LEVELS> &table, float height, float half, float alpha)
	{
		const float reach = (half + 1.0f) / span;
		for (int i = juce::jmax(0, static_cast<int>((height - reach) / TALLEST * LEVELS)); i <= juce::jmin(LEVELS - 1, static_cast<int>((height + reach) / TALLEST * LEVELS) + 1); ++i)
		{
			auto &one = table[static_cast<std::size_t>(i)];
			one = juce::jmax(one, alpha * share(0.5f + half - std::abs(TALLEST * static_cast<float>(i) / LEVELS - height) * span));
		}
	};
	for (std::size_t k = 0; k < look.rings.size(); ++k)
		if (look.fades[k] > 0.0f && look.rings[k] > 0.0f)
			trace(ringed, look.rings[k], LINE * fine, look.fades[k]);
	const float shown = share(look.now * span / 4.0f);
	if (look.now > 0.0f)
		trace(front, look.now, SURFACE * fine, shown);

	const auto wood = ink(made.wood), pale = ink(made.pale), ivory = ink(made.heart), colour = ink(look.colour);
	const auto bright = mix(colour, {255.0f, 255.0f, 255.0f}, 0.18f);
	const float alive = look.awake;
	const auto shell = mix(mix({0.0f, 0.0f, 0.0f}, wood, 0.72f), colour, 0.03f + 0.07f * alive), shellPiece = mix(mix(shell, colour, 0.05f + 0.10f * alive), pale, 0.03f);
	const float drawn = SLEEPING + (OUTLINE - SLEEPING) * alive, inked = 0.4f + 0.6f * alive, warmth = look.stored * look.now;
	const auto &field = look.figure->field();
	juce::Image::BitmapData pixels(picture, juce::Image::BitmapData::readWrite);
	for (const auto &dot : cuts[static_cast<std::size_t>(index)].dots)
	{
		const float covered = share(0.5f + dot.inside), line = inked * share(0.5f + drawn * fine - std::abs(dot.inside));
		auto now = dot.wood;
		if (covered > 0.0f)
		{
			const Moving here(field, dot.cell, span);
			const float piece = share(0.5f + here.moves * here.sharp), filled = share(0.5f + (look.now - dot.height) * span) * shown;
			auto matter = mix(shell, shellPiece, piece);
			if (filled > 0.0f)
			{
				auto lit = mix(wood, colour, piece);
				if (warmth > 0.0f)
					lit = mix(lit, ivory, share(0.5f + (here.moves - HEART) * here.sharp) * share(0.5f + (warmth - dot.height) * span * 0.25f));
				matter = mix(matter, lit, filled * look.body);
			}
			const auto level = static_cast<std::size_t>(dot.level);
			if (ringed[level] > 0.0f)
				matter = mix(matter, bright, ringed[level]);
			if (front[level] > 0.0f)
				matter = mix(matter, bright, front[level]);
			now = covered < 1.0f ? mix(now, matter, covered) : matter;
		}
		if (line > 0.0f)
			now = mix(now, colour, line);
		put(pixels.data, dot.at, now);
	}
}
